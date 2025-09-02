#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>
#include <iostream>
#include <fstream>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>

ISteamNetworkingSockets* pInterface = nullptr;
HSteamNetConnection hConnection = k_HSteamNetConnection_Invalid;

void ReceiveLoop(std::ofstream& outFile, std::atomic<size_t>& totalBytes, std::atomic<bool>& receivingDone) {
    while (!receivingDone) {
        ISteamNetworkingMessage* msg = nullptr;
        int numMsgs = pInterface->ReceiveMessagesOnConnection(hConnection, &msg, 1);
        if (numMsgs > 0 && msg) {
            if (msg->m_cbSize > 0) {
                outFile.write(static_cast<char*>(msg->m_pData), msg->m_cbSize);
                totalBytes += msg->m_cbSize;
                std::cout << "[Client] 🔹 Received " << msg->m_cbSize << " bytes, total = " << totalBytes.load() << "\n";
            }
            msg->Release();
        } else {
            std::this_thread::sleep_for(std::chrono::microseconds(100)); // tight loop
        }

        SteamNetConnectionInfo_t info;
        pInterface->GetConnectionInfo(hConnection, &info);
        if (info.m_eState == k_ESteamNetworkingConnectionState_ClosedByPeer ||
            info.m_eState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally)
            break;

        pInterface->RunCallbacks();
    }

    receivingDone = true;
}

bool WaitForConnection() {
    SteamNetConnectionInfo_t info;
    for (int i = 0; i < 100; ++i) {
        pInterface->GetConnectionInfo(hConnection, &info);
        if (info.m_eState == k_ESteamNetworkingConnectionState_Connected)
            return true;
        if (info.m_eState == k_ESteamNetworkingConnectionState_ClosedByPeer ||
            info.m_eState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally)
            return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    return false;
}

int main() {
    SteamDatagramErrMsg errMsg;
    if (!GameNetworkingSockets_Init(nullptr, errMsg)) {
        std::cerr << "Init failed: " << errMsg << "\n";
        return 1;
    }

    pInterface = SteamNetworkingSockets();
    SteamNetworkingIPAddr addr;
    addr.ParseString("130.149.221.219:12345"); // Replace with server IP

    hConnection = pInterface->ConnectByIPAddress(addr, 0, nullptr);
    if (hConnection == k_HSteamNetConnection_Invalid) {
        std::cerr << "[Client] ❌ Failed to connect.\n";
        return 1;
    }

    if (!WaitForConnection()) {
        std::cerr << "[Client] ❌ Connection failed or closed.\n";
        return 1;
    }

    std::cout << "[Client] Connected to server.\n";

    std::ofstream outFile("received_sns.zip", std::ios::binary);
    std::atomic<size_t> totalBytes(0);
    std::atomic<bool> receivingDone(false);

    std::thread recvThread(ReceiveLoop, std::ref(outFile), std::ref(totalBytes), std::ref(receivingDone));

    std::cout << "[Client] 📥 Press 'r' then Enter to send READY signal...\n";
    char input;
    std::cin >> input;
    while (input != 'r') {
        std::cout << "❗ Invalid input. Press 'r' to begin receiving the file...\n";
        std::cin >> input;
    }

    std::string request = "READY";
    pInterface->SendMessageToConnection(hConnection, request.c_str(), (uint32)request.size(), k_nSteamNetworkingSend_Reliable, nullptr);
    std::cout << "[Client] ✅ READY signal sent. Now receiving file...\n";

    auto start = std::chrono::high_resolution_clock::now();

    while (!receivingDone) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    auto end = std::chrono::high_resolution_clock::now();
    double seconds = std::chrono::duration<double>(end - start).count();
    double throughput = (totalBytes * 8.0) / (seconds * 1e6);

    std::cout << "[Client] ✅ File received (" << totalBytes << " bytes)\n";
    std::cout << "[Client] ⏱ Time: " << seconds << "s | 🚀 Throughput: " << throughput << " Mbps\n";

    recvThread.join();
    outFile.close();

    pInterface->CloseConnection(hConnection, 0, nullptr, false);
    GameNetworkingSockets_Kill();
    return 0;
}

