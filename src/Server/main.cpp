#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>

#include <iostream>
#include <atomic>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <thread>
#include <chrono>

#include "utils/types.hpp"
#include "NET/Packets/ChunkPacket.hpp"

static constexpr u16 Port = 7777;
static constexpr size_t Max_Clients = 32;

static ISteamNetworkingSockets *SNSInterface = nullptr;
static HSteamListenSocket ListenSocket = k_HSteamListenSocket_Invalid;
static HSteamNetPollGroup PollGroup = k_HSteamNetPollGroup_Invalid;
static std::set<HSteamNetConnection> Clients;
static std::atomic<bool> Running{true};

static int testArray[] = {0, 1, 2, 3, 4, 5, 6, 7};

static void DebugOutput(ESteamNetworkingSocketsDebugOutputType, const char *msg)
{
    printf("[GNS] %s\n", msg);
}

static void OnConnectionStatusChanged(SteamNetConnectionStatusChangedCallback_t *info)
{
    HSteamNetConnection conn = info->m_hConn;

    switch (info->m_info.m_eState)
    {
    case k_ESteamNetworkingConnectionState_Connecting:
        // we don't auto accept client
        if (Clients.size() >= Max_Clients)
        {
            SNSInterface->CloseConnection(conn, 0, "Server full", false);
            break;
        }
        if (SNSInterface->AcceptConnection(conn) != k_EResultOK ||
            !SNSInterface->SetConnectionPollGroup(conn, PollGroup))
        {
            SNSInterface->CloseConnection(conn, 0, nullptr, false);
            break;
        }
        break;
    case k_ESteamNetworkingConnectionState_Connected:
        Clients.insert(conn);
        printf("Client connected! (conn %u)\n", (unsigned)conn);
        break;

    case k_ESteamNetworkingConnectionState_ClosedByPeer:
    case k_ESteamNetworkingConnectionState_ProblemDetectedLocally:
        if (info->m_eOldState == k_ESteamNetworkingConnectionState_Connected)
        {
            printf("Client disconnected (conn %u): %s \n", (unsigned)conn, info->m_info.m_szEndDebug);
        }
        Clients.erase(conn);
        SNSInterface->CloseConnection(conn, 0, nullptr, false);
        break;

    default:
        break;
    }
}

int main()
{
    SteamDatagramErrMsg errMsg;
    if (!GameNetworkingSockets_Init(nullptr, errMsg))
    {
        fprintf(stderr, "GNS init failed: %s\n", errMsg);
        return 1;
    }
    SteamNetworkingUtils()->SetDebugOutputFunction(k_ESteamNetworkingSocketsDebugOutputType_Msg, DebugOutput);
    SNSInterface = SteamNetworkingSockets();

    SteamNetworkingIPAddr addr;
    addr.Clear();
    addr.m_port = Port;

    SteamNetworkingConfigValue_t opt;
    opt.SetPtr(k_ESteamNetworkingConfig_Callback_ConnectionStatusChanged, (void *)OnConnectionStatusChanged);

    ListenSocket = SNSInterface->CreateListenSocketIP(addr, 1, &opt);
    if (ListenSocket == k_HSteamListenSocket_Invalid)
    {
        fprintf(stderr, "Failed to listen on port %u \n", (unsigned)Port);
        return 1;
    }

    PollGroup = SNSInterface->CreatePollGroup();
    std::signal(SIGINT, [](int)
                { Running = false; });
    printf("Started a server on port %u...\n", (unsigned)Port);

    while (Running)
    {
        ISteamNetworkingMessage *msgs[16];

        int n = SNSInterface->ReceiveMessagesOnPollGroup(PollGroup, msgs, 16);

        for (int i = 0; i < n; ++i)
        {
            Net::Buffer readBuffer{};
            readBuffer.data = static_cast<u8 *>(msgs[i]->m_pData);
            readBuffer.size = msgs[i]->m_cbSize;
            readBuffer.index = 0;

            Net::ChunkPacket packet{};
            if (packet.Read(readBuffer))
            {
                printf("Client %u sent %d elements:", (unsigned)msgs[i]->m_conn, packet.numElements);
                for (int j = 0; j < packet.numElements; ++j)
                    printf(" %d", packet.elements[j]);
                printf("\n");

                // echo the original bytes straight back
                EResult result = SNSInterface->SendMessageToConnection(
                    msgs[i]->m_conn, msgs[i]->m_pData, msgs[i]->m_cbSize,
                    k_nSteamNetworkingSend_ReliableNoNagle, nullptr);

                if (result != k_EResultOK)
                    printf("Failed to echo message (EResult %d).\n", (int)result);
            }
            else
            {
                printf("Client %u sent an invalid packet.\n", (unsigned)msgs[i]->m_conn);
            }

            msgs[i]->Release();
        }
        SNSInterface->RunCallbacks();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    printf("Shutting down.. \n");
    for (HSteamNetConnection c : Clients)
    {
        SNSInterface->CloseConnection(c, 0, "Sever Shutdown", true);
    }
    SNSInterface->CloseListenSocket(ListenSocket);
    SNSInterface->DestroyPollGroup(PollGroup);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    GameNetworkingSockets_Kill();
    return 0;
}