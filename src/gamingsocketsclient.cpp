#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>
#include <iostream>
#include <string>
void InitSteamNetworkingSockets() {
    SteamDatagramErrMsg errMsg;
    if (!GameNetworkingSockets_Init(nullptr, errMsg))
        std::cerr << "GameNetworkingSockets_Init failed. " << errMsg << std::endl;
}
// 客户端类
class GuessNumberClient {
public:
    GuessNumberClient() {
        pInterface = SteamNetworkingSockets();
    }

    ~GuessNumberClient() {
        GameNetworkingSockets_Kill();
    }

    void Run(const SteamNetworkingIPAddr &serverAddr) {
        HSteamNetConnection hConnection = pInterface->ConnectByIPAddress(serverAddr, 0, nullptr);
        if (hConnection == k_HSteamNetConnection_Invalid)
            throw std::runtime_error("Failed to create connection");

        std::cout << "Client connecting..." << std::endl;

        while (!g_bQuit) {
            PollIncomingMessages();
            SendGuess(hConnection);
        }

        pInterface->CloseConnection(hConnection, 0, nullptr, false);
    }
 

private:
    ISteamNetworkingSockets* pInterface;
    bool g_bQuit = false;


    void PollIncomingMessages() {
        ISteamNetworkingMessage *pIncomingMsg = nullptr;
        if (pInterface->ReceiveMessagesOnConnection(0, &pIncomingMsg, 1) > 0) {
            std::string receivedMsg((const char*)pIncomingMsg->m_pData, pIncomingMsg->m_cbSize);
             std::cout << "Received from server: " << receivedMsg << std::endl; // After receiving a response
            

            if (receivedMsg == "Correct!") {
                g_bQuit = true;
            }

            pIncomingMsg->Release();
        }
    }

    void SendGuess(HSteamNetConnection hConnection) {
        std::string guess;
        std::cout << "Enter your guess: ";
        std::getline(std::cin, guess);
        std::cout << "Guess sent: " << guess << std::endl; // After sending a guess

        if (!guess.empty()) {
            pInterface->SendMessageToConnection(hConnection, guess.c_str(), (uint32)guess.size(), k_nSteamNetworkingSend_Reliable, nullptr);
        }
    }
};

int main() {
    InitSteamNetworkingSockets();

    SteamNetworkingIPAddr serverAddr;
    serverAddr.SetIPv4(0x7f000001 /*127.0.0.1*/, 27016);
    GuessNumberClient client;
    client.Run(serverAddr);
    return 0;
}

