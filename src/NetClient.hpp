#pragma once

#include <steam/steamnetworkingsockets.h>
#include <steam/steamnetworkingtypes.h>

#include <chrono>
#include <deque>
#include <functional>
#include <string>

#include "Net/Packets/PacketTypes.hpp"
#include "Net/ReadFunctions.hpp"
#include "Net/WriteFunctions.hpp"
#include "Net/Packets/ChunkPacket.hpp"


namespace Net
{
    enum class State
    {
        Disconnected,
        Connecting,
        Connected,
        Failed
    };

    // Non-blocking GameNetworkingSockets client.
    // Call Poll() once per frame; Send() can be called any time after IsConnected() is true.
    class NetClient
    {
    public:
        // Called for each chunk packet received.
        using ChunkHandler = std::function<void(const ChunkPacket &)>;

        NetClient();
        ~NetClient();

        NetClient(const NetClient &) = delete;
        NetClient &operator=(const NetClient &) = delete;

        // Starts connecting and returns immediately. Progress happens in Poll().
        bool Connect(const std::string &address, float timeoutSeconds = 5.0f);

        // Runs callbacks, handles the connect timeout and dispatches received messages.
        void Poll();

        // Sends a reliable message. Returns false if not connected or the send failed.
        template <typename Packet>
        bool Send(const Packet &packet, int flags = k_nSteamNetworkingSend_ReliableNoNagle)
        {
            if (!IsConnected())
                return false;

            u8 storage[1 + Packet::MaxSize];
            Buffer buffer{};
            buffer.data = storage;
            buffer.size = sizeof(storage);
            buffer.index = 0;

            WriteByte(buffer, static_cast<u8>(Packet::Type));
            packet.Write(buffer);

            return m_iface->SendMessageToConnection(
                       m_conn, storage, static_cast<uint32>(buffer.index), flags, nullptr) == k_EResultOK;
        }

        void Disconnect();

        State GetState() const { return m_state; }
        bool IsConnected() const { return m_state == State::Connected; }

        void SetChunkHandler(ChunkHandler handler) { m_onChunk = std::move(handler); }
        int GetPingMs() const;

    private:
        void Dispatch(Buffer &buffer);
        static void StatusChangedThunk(SteamNetConnectionStatusChangedCallback_t *info);
        void OnStatusChanged(SteamNetConnectionStatusChangedCallback_t *info);
        void CloseFailed();

        using Clock = std::chrono::steady_clock;

        ISteamNetworkingSockets *m_iface = nullptr;
        HSteamNetConnection m_conn = k_HSteamNetConnection_Invalid;
        State m_state = State::Disconnected;
        bool m_ownsInit = false;

        std::string m_address;
        Clock::time_point m_connectStart;
        std::chrono::duration<float> m_connectTimeout{5.0f};

        std::deque<Clock::time_point> m_pendingSends;
        ChunkHandler m_onChunk;

        static int s_initCount;
    };
}
