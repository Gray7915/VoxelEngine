#pragma once

#include <steam/steamnetworkingtypes.h>

#include <chrono>
#include <deque>
#include <functional>
#include <string>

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
        using MessageHandler = std::function<void(const std::string &msg, double rttMs)>;

        NetClient();
        ~NetClient();

        NetClient(const NetClient &) = delete;
        NetClient &operator=(const NetClient &) = delete;

        // Starts connecting and returns immediately. Progress happens in Poll().
        bool Connect(const std::string &address, float timeoutSeconds = 5.0f);

        // Runs callbacks, handles the connect timeout and dispatches received messages.
        void Poll();

        // Sends a reliable message. Returns false if not connected or the send failed.
        bool Send(const std::string &msg);

        void Disconnect();

        State GetState() const { return m_state; }
        bool IsConnected() const { return m_state == State::Connected; }

        void SetMessageHandler(MessageHandler handler) { m_onMessage = std::move(handler); }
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
        MessageHandler m_onMessage;

        static int s_initCount;
    };
}
