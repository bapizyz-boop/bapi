#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>
#include <iostream>
#include <random>
#include <string>
#include <thread>
#include <chrono>
#include <ctime>
#include <vector>
#include <algorithm>

#define DATA_SIZE_MB 100
#define CHUNK_SIZE (32 * 1024)  // 32KB chunks for performance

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
        serverLocalAddr.m_port = nPort;

        hListenSocket = pInterface->CreateListenSocketIP(serverLocalAddr, 0, nullptr);
        if (hListenSocket == k_HSteamListenSocket_Invalid) {
            throw std::runtime_error("Failed to listen on port " + std::to_string(nPort));
        }

        std::cout << "Server listening on port " << nPort << std::endl;

        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        secretNumber = std::rand() % 100 + 1;
        std::cout << "Secret number is " << secretNumber << std::endl;

        SteamNetworkingUtils()->SetDebugOutputFunction(k_ESteamNetworkingSocketsDebugOutputType_Msg, SteamNetDebugOutput);
        SteamNetworkingUtils()->SetGlobalCallback_SteamNetConnectionStatusChanged(SteamNetConnectionStatusChangedCallback);

        while (!g_bQuit) {
            PollIncomingMessages();
            PollConnectionStateChanges();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }

        pInterface->CloseListenSocket(hListenSocket);
    }

private:
    ISteamNetworkingSockets* pInterface;
    HSteamListenSocket hListenSocket;
    HSteamNetPollGroup pPollGroup;
    bool g_bQuit = false;
    int secretNumber;
    static GuessNumberServer* serverInstance;

    void PollIncomingMessages() {
        ISteamNetworkingMessage* pIncomingMsg = nullptr;
        int numMsgs = pInterface->ReceiveMessagesOnPollGroup(pPollGroup, &pIncomingMsg, 1);
        if (numMsgs > 0 && pIncomingMsg != nullptr) {
            std::string receivedMsg(static_cast<const char*>(pIncomingMsg->m_pData), pIncomingMsg->m_cbSize);
            std::cout << "Received message: " << receivedMsg << " from client." << std::endl;

            if (receivedMsg == "SEND_DATA") {
                SendLargeData(pIncomingMsg->m_conn);
            } else {
                int guess = std::stoi(receivedMsg);
                std::string response;
                if (guess > secretNumber) response = "Too high!";
                else if (guess < secretNumber) response = "Too low!";
                else {
                    response = "Correct!";
                    g_bQuit = true;
                }
                pInterface->SendMessageToConnection(pIncomingMsg->m_conn, response.c_str(), response.length(), k_nSteamNetworkingSend_Reliable, nullptr);
            }
            pIncomingMsg->Release();
        }
    }

    void PollConnectionStateChanges() {
        pInterface->RunCallbacks();
    }

    static void SteamNetDebugOutput(ESteamNetworkingSocketsDebugOutputType eType, const char *pszMsg) {
        std::cout << pszMsg << std::endl;
    }

    static void SteamNetConnectionStatusChangedCallback(SteamNetConnectionStatusChangedCallback_t* pInfo) {
        if (serverInstance == nullptr) return;
        GuessNumberServer* server = serverInstance;
        switch (pInfo->m_info.m_eState) {
            case k_ESteamNetworkingConnectionState_Connecting:
                server->OnConnectionRequest(pInfo);
                break;
            case k_ESteamNetworkingConnectionState_Connected:
                std::cout << "Connection established with client." << std::endl;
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
            std::cout << "Can't accept connection." << std::endl;
            return;
        }

        if (!pInterface->SetConnectionPollGroup(pInfo->m_hConn, pPollGroup)) {
            pInterface->CloseConnection(pInfo->m_hConn, 0, nullptr, false);
            std::cout << "Failed to set poll group." << std::endl;
            return;
        }
        std::cout << "Connection request from " << pInfo->m_info.m_szConnectionDescription << std::endl;
    }

    void OnConnectionClosed(SteamNetConnectionStatusChangedCallback_t* pInfo) {
        std::cout << "Connection closed." << std::endl;
        pInterface->CloseConnection(pInfo->m_hConn, 0, nullptr, false);
    }

    void SendLargeData(HSteamNetConnection conn) {
        static std::vector<char> data(DATA_SIZE_MB * 1024 * 1024, 'A');
        std::cout << "\n📡 Sending 100MB of data to client...\n";
        size_t offset = 0;

        while (offset < data.size()) {
            size_t sendSize = std::min((size_t)CHUNK_SIZE, data.size() - offset);
            EResult result = pInterface->SendMessageToConnection(
                conn, &data[offset], sendSize,
                k_nSteamNetworkingSend_Unreliable | k_nSteamNetworkingSend_NoDelay,
                nullptr);
            if (result != k_EResultOK) {
                std::cerr << "❌ Failed sending chunk at offset " << offset << std::endl;
                break;
            }
            offset += sendSize;
            std::cout << "✅ Sent chunk: " << sendSize << " bytes, Offset: " << offset << std::endl;
        }

        std::string endMsg = "END";
        pInterface->SendMessageToConnection(conn, endMsg.c_str(), (uint32)endMsg.size(), k_nSteamNetworkingSend_Unreliable, nullptr);
        std::cout << "✅ Completed sending 100MB to client!\n";
    }
};

GuessNumberServer* GuessNumberServer::serverInstance = nullptr;

int main() {
    SteamDatagramErrMsg errMsg;
    if (!GameNetworkingSockets_Init(nullptr, errMsg)) {
        std::cerr << "GameNetworkingSockets_Init failed. " << errMsg << std::endl;
        return 1;
    }
    GuessNumberServer server;
    server.Run(27015);
    GameNetworkingSockets_Kill();
    return 0;
}

