#include "NetClient.hpp"

#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>

#include <cstdint>
#include <cstdio>
#include <thread>
#include <utility>
#include <vector>

namespace Net
{
    int NetClient::s_initCount = 0;

    NetClient::NetClient()
    {
        if (s_initCount == 0)
        {
            SteamDatagramErrMsg errMsg;
            if (!GameNetworkingSockets_Init(nullptr, errMsg))
            {
                fprintf(stderr, "GNS init failed: %s\n", errMsg);
                return;
            }
        }
        ++s_initCount;
        m_ownsInit = true;
        m_iface = SteamNetworkingSockets();
    }

    NetClient::~NetClient()
    {
        bool wasConnected = (m_conn != k_HSteamNetConnection_Invalid && m_state == State::Connected);
        Disconnect();

        if (m_ownsInit && --s_initCount == 0)
        {
            // Give the lingering close a moment to flush before tearing the library down.
            if (wasConnected)
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            GameNetworkingSockets_Kill();
        }
    }

    bool NetClient::Connect(const std::string &address, float timeoutSeconds)
    {
        if (!m_iface)
            return false;

        if (m_conn != k_HSteamNetConnection_Invalid)
            Disconnect();

        SteamNetworkingIPAddr addr;
        addr.Clear();
        if (!addr.ParseString(address.c_str()))
        {
            fprintf(stderr, "Bad address: %s\n", address.c_str());
            m_state = State::Failed;
            return false;
        }

        // Pass `this` as connection user data so the static callback can find this instance.
        SteamNetworkingConfigValue_t opts[2];
        opts[0].SetPtr(k_ESteamNetworkingConfig_Callback_ConnectionStatusChanged,
                       (void *)&NetClient::StatusChangedThunk);
        opts[1].SetInt64(k_ESteamNetworkingConfig_ConnectionUserData,
                         static_cast<int64_t>(reinterpret_cast<intptr_t>(this)));

        m_conn = m_iface->ConnectByIPAddress(addr, 2, opts);
        if (m_conn == k_HSteamNetConnection_Invalid)
        {
            fprintf(stderr, "Failed to start connection to %s.\n", address.c_str());
            m_state = State::Failed;
            return false;
        }

        m_address = address;
        m_state = State::Connecting;
        m_connectStart = Clock::now();
        m_connectTimeout = std::chrono::duration<float>(timeoutSeconds);
        m_pendingSends.clear();
        return true;
    }

    void NetClient::StatusChangedThunk(SteamNetConnectionStatusChangedCallback_t *info)
    {
        auto *self = reinterpret_cast<NetClient *>(static_cast<intptr_t>(info->m_info.m_nUserData));
        if (self)
            self->OnStatusChanged(info);
    }

    void NetClient::OnStatusChanged(SteamNetConnectionStatusChangedCallback_t *info)
    {
        if (info->m_hConn != m_conn)
            return;

        switch (info->m_info.m_eState)
        {
        case k_ESteamNetworkingConnectionState_Connected:
            printf("Connection to %s succeeded.\n", m_address.c_str());
            m_state = State::Connected;
            break;

        case k_ESteamNetworkingConnectionState_ClosedByPeer:
        case k_ESteamNetworkingConnectionState_ProblemDetectedLocally:
            printf("Connection lost/failed: %s\n", info->m_info.m_szEndDebug);
            CloseFailed();
            break;

        default:
            break;
        }
    }

    void NetClient::CloseFailed()
    {
        if (m_conn != k_HSteamNetConnection_Invalid)
            m_iface->CloseConnection(m_conn, 0, nullptr, false);
        m_conn = k_HSteamNetConnection_Invalid;
        m_state = State::Failed;
        m_pendingSends.clear();
    }

    void NetClient::Poll()
    {
        if (!m_iface)
            return;

        m_iface->RunCallbacks();

        if (m_state == State::Connecting && Clock::now() - m_connectStart > m_connectTimeout)
        {
            printf("Connection to %s timed out.\n", m_address.c_str());
            CloseFailed();
            return;
        }

        if (m_state != State::Connected)
            return;

        ISteamNetworkingMessage *msgs[16];
        for (;;)
        {
            int n = m_iface->ReceiveMessagesOnConnection(m_conn, msgs, 16);
            if (n < 0)
            {
                puts("ReceiveMessagesOnConnection failed.");
                break;
            }
            if (n == 0)
                break;

            auto receiveTime = Clock::now();
            std::vector<ChunkPacket> received;
            received.reserve(n);

            for (int i = 0; i < n; ++i)
            {
                Buffer readBuffer{};
                readBuffer.data = static_cast<u8 *>(msgs[i]->m_pData);
                readBuffer.size = msgs[i]->m_cbSize;
                readBuffer.index = 0;

                ChunkPacket packet{};
                if (packet.Read(readBuffer))
                    received.push_back(packet);
                else
                    puts("Discarded invalid packet.");

                msgs[i]->Release();
            }

            for (const ChunkPacket &packet : received)
            {
                if (m_onChunk)
                    m_onChunk(packet);
                else
                    printf("Received chunk with %d elements\n", packet.numElements);

                if (m_state != State::Connected)
                    break;
            }
        }
    }

    bool NetClient::Send(const ChunkPacket &packet)
    {
        if (!IsConnected())
            return false;

        if (packet.numElements < 0 || packet.numElements > static_cast<int>(MaxElements))
            return false;

        u8 storage[4 + MaxElements * 4];
        Buffer buffer{};
        buffer.data = storage;
        buffer.size = sizeof(storage);
        buffer.index = 0;

        packet.Write(buffer);

        return m_iface->SendMessageToConnection(m_conn, storage, static_cast<uint32>(buffer.index), k_nSteamNetworkingSend_ReliableNoNagle, nullptr) == k_EResultOK;
    }

    void NetClient::Disconnect()
    {
        if (m_conn != k_HSteamNetConnection_Invalid && m_iface)
            m_iface->CloseConnection(m_conn, 0, "Goodbye", true);

        m_conn = k_HSteamNetConnection_Invalid;
        m_state = State::Disconnected;
        m_pendingSends.clear();
    }

    int NetClient::GetPingMs() const
    {
        if (m_state != State::Connected)
            return -1;
        SteamNetConnectionRealTimeStatus_t status;
        if (m_iface->GetConnectionRealTimeStatus(m_conn, &status, 0, nullptr) != k_EResultOK)
            return -1;
        return status.m_nPing;
    }
}
