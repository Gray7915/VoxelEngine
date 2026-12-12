#pragma once

#include <steam/steamnetworkingtypes.h>

#include <chrono>
#include <deque>
#include <functional>
#include <string>

#include "Net/Packets/ChunkPacket.hpp"

class ISteamNetworkingSockets;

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
        // rttMs is the round-trip time of the matching send, or -1 if there was no matching send.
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
        bool Send(const ChunkPacket &packet);
        
        void Disconnect();

        State GetState() const { return m_state; }
        bool IsConnected() const { return m_state == State::Connected; }

        void SetChunkHandler(ChunkHandler handler) { m_onChunk = std::move(handler); }
        int GetPingMs() const;

    private:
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
        std::function<void(const Net::ChunkPacket &)> m_onChunk;

        static int s_initCount;
    };
}
