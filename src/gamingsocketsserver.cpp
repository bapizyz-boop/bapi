#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>
#include <iostream>
#include <random>
#include <string>
#include <thread>
#include <chrono>

// Initialize SteamNetworkingSockets library
void InitSteamNetworkingSockets() {
    SteamDatagramErrMsg errMsg;
    if (!GameNetworkingSockets_Init(nullptr, errMsg)) {
        std::cerr << "GameNetworkingSockets_Init failed: " << errMsg << std::endl;
    }
}

// Server class
class GuessNumberServer {
public:
    GuessNumberServer() : secretNumber(rand() % 100 + 1) {
        std::srand(static_cast<unsigned int>(std::time(nullptr))); // Seed the random generator
        pInterface = SteamNetworkingSockets();
    }

    ~GuessNumberServer() {
        GameNetworkingSockets_Kill();
    }

    void Run(uint16 nPort) {
        SteamNetworkingIPAddr serverLocalAddr;
        serverLocalAddr.Clear();
        serverLocalAddr.m_port = nPort;

        HSteamListenSocket hListenSocket = pInterface->CreateListenSocketIP(serverLocalAddr, 0, nullptr);
        if (hListenSocket == k_HSteamListenSocket_Invalid)
            throw std::runtime_error("Failed to listen on port " + std::to_string(nPort));

        HSteamNetPollGroup pollGroup = pInterface->CreatePollGroup();
        if (pollGroup == k_HSteamNetPollGroup_Invalid)
            throw std::runtime_error("Failed to create poll group");

        std::cout << "Server listening on port " << nPort << std::endl;

        // Main loop
        while (!g_bQuit) {
            PollIncomingMessages(pollGroup);
        }

        pInterface->CloseListenSocket(hListenSocket);
        pInterface->DestroyPollGroup(pollGroup);
    }

private:
    ISteamNetworkingSockets* pInterface;
    bool g_bQuit = false;
    int secretNumber;

    void PollIncomingMessages(HSteamNetPollGroup pollGroup) {
        ISteamNetworkingMessage *pIncomingMsg = nullptr;
        int numMsgs = pInterface->ReceiveMessagesOnPollGroup(pollGroup, &pIncomingMsg, 1);
        if (numMsgs > 0) {
            std::string receivedMsg((const char*)pIncomingMsg->m_pData, pIncomingMsg->m_cbSize);
            std::cout << "Received message: " << receivedMsg << " from client." << std::endl;

            int guess;
            try {
                guess = std::stoi(receivedMsg);
            } catch (const std::exception& e) {
                std::cerr << "Error: invalid input received \"" << receivedMsg << "\"." << std::endl;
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
                g_bQuit = true; // Correct guess, prepare to quit
            }

            std::cout << "Sending response to client: " << response << std::endl;
            pInterface->SendMessageToConnection(pIncomingMsg->m_conn, response.c_str(), response.length(), k_nSteamNetworkingSend_Reliable, nullptr);
            pIncomingMsg->Release();
        } else if (numMsgs < 0) {
            std::cerr << "Error receiving messages." << std::endl;
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(10)); // Prevent CPU spin
        }
    }
};

int main() {
    InitSteamNetworkingSockets();
    GuessNumberServer server;
    server.Run(27016);  // Example port
    return 0;
}


