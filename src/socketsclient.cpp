#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <mutex>

#define CHUNK_SIZE 1024

std::mutex cout_mutex;

class FastClient {
public:
    FastClient() {
        pInterface = SteamNetworkingSockets();
    }

    ~FastClient() {
        GameNetworkingSockets_Kill();
    }

    void Run(const SteamNetworkingIPAddr& serverAddr) {
        char addrStr[SteamNetworkingIPAddr::k_cchMaxString];
        serverAddr.ToString(addrStr, sizeof(addrStr), false);
        HSteamNetConnection hConnection = pInterface->ConnectByIPAddress(serverAddr, 0, nullptr);

        if (hConnection == k_HSteamNetConnection_Invalid) {
            throw std::runtime_error("Failed to create connection");
        }

        std::cout << "Connecting to server at: " << addrStr << std::endl;

        std::thread recvThread(&FastClient::PollIncomingMessages, this, hConnection);

        // Brief pause to ensure connection is established
        std::this_thread::sleep_for(std::chrono::seconds(1));

        // Request 100MB data
        std::string cmd = "SEND_DATA";
        pInterface->SendMessageToConnection(hConnection, cmd.c_str(), cmd.size(), k_nSteamNetworkingSend_Reliable, nullptr);
        std::cout << "Requested 100MB of data from server." << std::endl;

        recvThread.join();
        pInterface->CloseConnection(hConnection, 0, nullptr, false);
    }

private:
    ISteamNetworkingSockets* pInterface;
    bool receiving = true;

    void PollIncomingMessages(HSteamNetConnection hConnection) {
        size_t totalBytesReceived = 0;
        std::chrono::time_point<std::chrono::high_resolution_clock> startTime, endTime;
        bool started = false;

        while (receiving) {
            ISteamNetworkingMessage* pIncomingMsg = nullptr;
            int numMsgs = pInterface->ReceiveMessagesOnConnection(hConnection, &pIncomingMsg, 1);
            if (numMsgs > 0 && pIncomingMsg != nullptr) {
                std::string msg(static_cast<const char*>(pIncomingMsg->m_pData), pIncomingMsg->m_cbSize);

                if (msg == "END") {
                    endTime = std::chrono::high_resolution_clock::now();
                    std::cout << "\n[INFO] Transmission complete. Total: " << totalBytesReceived / (1024.0 * 1024.0) << " MB" << std::endl;

                    std::chrono::duration<double> duration = endTime - startTime;
                    std::cout << "[INFO] Flow Completion Time: " << duration.count() << " seconds" << std::endl;
                    std::cout << "[INFO] Throughput: " << (totalBytesReceived / (1024.0 * 1024.0)) / duration.count() << " MB/s" << std::endl;

                    receiving = false;
                    pIncomingMsg->Release();
                    break;
                }

                if (!started) {
                    startTime = std::chrono::high_resolution_clock::now();
                    started = true;
                }

                totalBytesReceived += pIncomingMsg->m_cbSize;
                std::cout << "Received chunk: " << pIncomingMsg->m_cbSize << " bytes, Total: " << totalBytesReceived << "\r" << std::flush;
                pIncomingMsg->Release();
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
};

int main() {
    SteamDatagramErrMsg errMsg;
    if (!GameNetworkingSockets_Init(nullptr, errMsg)) {
        std::cerr << "Failed to initialize networking: " << errMsg << std::endl;
        return 1;
    }

    SteamNetworkingIPAddr serverAddr;
    serverAddr.SetIPv4(0x7f000001 /* 127.0.0.1 */, 27015);

    FastClient client;
    client.Run(serverAddr);

    GameNetworkingSockets_Kill();
    return 0;
}

