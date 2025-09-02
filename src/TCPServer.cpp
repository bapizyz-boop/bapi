#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <vector>
#include <cstdlib>
#include <stdexcept>
#include <algorithm>

class GuessNumberServer {
public:
    GuessNumberServer() {
        pInterface = SteamNetworkingSockets();
        pPollGroup = pInterface->CreatePollGroup();
        std::cout << "Poll group created: " << pPollGroup << std::endl;
        serverInstance = this;
    }

    ~GuessNumberServer() {
        pInterface->DestroyPollGroup(pPollGroup);
        GameNetworkingSockets_Kill();
    }

    void Run(uint16 nPort) {
        SteamNetworkingIPAddr serverLocalAddr;
        serverLocalAddr.Clear();
        serverLocalAddr.SetIPv4(0, nPort);  // Bind to 0.0.0.0

        hListenSocket = pInterface->CreateListenSocketIP(serverLocalAddr, 0, nullptr);
        if (hListenSocket == k_HSteamListenSocket_Invalid) {
            throw std::runtime_error("Failed to listen on port " + std::to_string(nPort));
        }

        std::cout << "Server listening on port " << nPort << std::endl;

        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        secretNumber = 42;
        std::cout << "Secret number is " << secretNumber << std::endl;

        SteamNetworkingUtils()->SetDebugOutputFunction(k_ESteamNetworkingSocketsDebugOutputType_Msg, SteamNetDebugOutput);
        SteamNetworkingUtils()->SetGlobalCallback_SteamNetConnectionStatusChanged(SteamNetConnectionStatusChangedCallback);

        while (!g_bQuit) {
            PollIncomingMessages();
            pInterface->RunCallbacks(); // FIX: use sockets interface
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        pInterface->CloseListenSocket(hListenSocket);
    }

private:
    ISteamNetworkingSockets* pInterface{};
    HSteamListenSocket hListenSocket{};
    HSteamNetPollGroup pPollGroup{};
    bool g_bQuit = false;
    int secretNumber = 42;
    static GuessNumberServer* serverInstance;

    std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
    std::chrono::time_point<std::chrono::high_resolution_clock> endTime;
    size_t totalBytesReceived = 0;
    size_t totalBytesSent = 0;

    // --- Window-paced 100MB sender (32KB chunks, no per-send flush) ---
    static bool Send100MBWithPacing(ISteamNetworkingSockets* pIf, HSteamNetConnection conn) {
        const size_t TOTAL  = 100ull * 1024 * 1024;
        const size_t CHUNK  = 32 * 1024;                         // 32 KB
        const int    FLAGS  = k_nSteamNetworkingSend_Reliable;   // let it batch
        const int64  WINDOW = 2 * 1024 * 1024;                   // 2 MB in-flight reliable bytes

        std::vector<char> payload(CHUNK, 'X');
        size_t sent = 0;
        auto t0 = std::chrono::high_resolution_clock::now();

        SteamNetConnectionRealTimeStatus_t st{}; // FIX: correct type

        while (sent < TOTAL) {
            // Check connection state
            SteamNetConnectionInfo_t info{};
            pIf->GetConnectionInfo(conn, &info);
            if (info.m_eState != k_ESteamNetworkingConnectionState_Connected) {
                std::cerr << "[❌] Connection not connected, state=" << (int)info.m_eState << "\n";
                return false;
            }

            // Pace by in-flight reliable bytes
            pIf->GetConnectionRealTimeStatus(conn, &st, 0, nullptr);
            int64 inflight = (int64)st.m_cbPendingReliable + (int64)st.m_cbSentUnackedReliable;
            if (inflight >= WINDOW) {
                // Drain any incoming (keep the pipe breathing)
                ISteamNetworkingMessage* tmp = nullptr;
                while (pIf->ReceiveMessagesOnConnection(conn, &tmp, 1) > 0) {
                    tmp->Release();
                }
                pIf->RunCallbacks(); // FIX
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                continue;
            }

            // Prepare and send next chunk
            size_t len = std::min(CHUNK, TOTAL - sent);
            EResult r = pIf->SendMessageToConnection(conn, payload.data(), (uint32)len, FLAGS, nullptr);
            if (r == k_EResultOK) {
                sent += len;
            } else if (r == k_EResultLimitExceeded) {
                // Window tight: pump & retry
                ISteamNetworkingMessage* tmp = nullptr;
                while (pIf->ReceiveMessagesOnConnection(conn, &tmp, 1) > 0) tmp->Release();
                pIf->RunCallbacks(); // FIX
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            } else {
                std::cerr << "[❌] Send failed with code " << r << " at " << sent << " bytes\n";
                return false;
            }
        }

        auto t1 = std::chrono::high_resolution_clock::now();
        double sec  = std::chrono::duration<double>(t1 - t0).count();
        double mbps = (sent * 8.0) / (sec * 1e6);
        std::cout << "[✅] 100MB data sent in " << sec << " s | 🚀 " << mbps << " Mbps\n";
        return true;
    }

    void PollIncomingMessages() {
        ISteamNetworkingMessage* pIncomingMsg = nullptr;
        int numMsgs = pInterface->ReceiveMessagesOnPollGroup(pPollGroup, &pIncomingMsg, 1);
        if (numMsgs > 0 && pIncomingMsg != nullptr) {
            std::string receivedMsg(static_cast<char*>(pIncomingMsg->m_pData), pIncomingMsg->m_cbSize);
            std::cout << "Received message: " << receivedMsg << " from client." << std::endl;

            totalBytesReceived += pIncomingMsg->m_cbSize;

            int guess;
            try {
                guess = std::stoi(receivedMsg);
            } catch (const std::exception&) {
                std::cerr << "Invalid input: " << receivedMsg << std::endl;
                pIncomingMsg->Release();
                return;
            }

            std::string response;
            if (guess > secretNumber) {
                response = "Too high!";
            } else if (guess < secretNumber) {
                response = "Too low!";
            } else {
                response = "Correct!";
                endTime = std::chrono::high_resolution_clock::now();
                g_bQuit = true; // we will still send 100MB before loop exits
            }

            totalBytesSent += response.size();
            pInterface->SendMessageToConnection(
                pIncomingMsg->m_conn,
                response.c_str(),
                (uint32)response.length(),
                k_nSteamNetworkingSend_Reliable,
                nullptr
            );

            if (g_bQuit) {
                auto flowDuration = endTime - startTime;
                double seconds = std::chrono::duration<double>(flowDuration).count();
                double throughputMbps = (totalBytesReceived + totalBytesSent) * 8.0 / (seconds * 1024 * 1024);

                std::cout << "\n✅ Flow Completion Time: " << seconds << " s\n";
                std::cout << "🚀 Throughput: " << throughputMbps << " Mbps\n";

                std::cout << "[⏳] Waiting 500ms before 100MB transfer...\n";
                std::this_thread::sleep_for(std::chrono::milliseconds(500));

                std::cout << "[📤] Sending 100MB to client...\n";
                HSteamNetConnection conn = pIncomingMsg->m_conn;
                (void)Send100MBWithPacing(pInterface, conn);
            }

            pIncomingMsg->Release();
        } else if (numMsgs < 0) {
            std::cerr << "Error receiving messages." << std::endl;
        }
    }

    static void SteamNetDebugOutput(ESteamNetworkingSocketsDebugOutputType, const char *pszMsg) {
        std::cout << "[SteamNet] " << pszMsg << std::endl;
    }

    static void SteamNetConnectionStatusChangedCallback(SteamNetConnectionStatusChangedCallback_t* pInfo) {
        if (serverInstance == nullptr) return;
        GuessNumberServer* server = serverInstance;

        switch (pInfo->m_info.m_eState) {
            case k_ESteamNetworkingConnectionState_Connecting:
                server->OnConnectionRequest(pInfo);
                break;
            case k_ESteamNetworkingConnectionState_Connected:
                server->startTime = std::chrono::high_resolution_clock::now();
                std::cout << "Client connected." << std::endl;
                break;
            case k_ESteamNetworkingConnectionState_ClosedByPeer:
            case k_ESteamNetworkingConnectionState_ProblemDetectedLocally:
                server->OnConnectionClosed(pInfo);
                break;
            default:
                break;
        }
    }

    void OnConnectionRequest(SteamNetConnectionStatusChangedCallback_t* pInfo) {
        if (pInterface->AcceptConnection(pInfo->m_hConn) != k_EResultOK) {
            pInterface->CloseConnection(pInfo->m_hConn, 0, nullptr, false);
            std::cout << "Can't accept connection.\n";
            return;
        }

        if (!pInterface->SetConnectionPollGroup(pInfo->m_hConn, pPollGroup)) {
            pInterface->CloseConnection(pInfo->m_hConn, 0, nullptr, false);
            std::cout << "Failed to set poll group.\n";
            return;
        }

        std::cout << "Accepted connection: " << pInfo->m_info.m_szConnectionDescription << std::endl;
    }

    void OnConnectionClosed(SteamNetConnectionStatusChangedCallback_t* pInfo) {
        std::cout << "Connection closed or problem detected.\n";
        pInterface->CloseConnection(pInfo->m_hConn, 0, nullptr, false);
    }
};

GuessNumberServer* GuessNumberServer::serverInstance = nullptr;

int main() {
    SteamDatagramErrMsg errMsg;
    if (!GameNetworkingSockets_Init(nullptr, errMsg)) {
        std::cerr << "GameNetworkingSockets_Init failed: " << errMsg << std::endl;
        return 1;
    }

    GuessNumberServer server;
    server.Run(12345);

    GameNetworkingSockets_Kill();
    return 0;
}






























