#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>
#include <iostream>
#include <fstream>
#include <thread>
#include <vector>
#include <chrono>

ISteamNetworkingSockets* pInterface = nullptr;
HSteamListenSocket hListenSocket;
HSteamNetPollGroup hPollGroup;
HSteamNetConnection clientConn = k_HSteamNetConnection_Invalid;
bool g_bQuit = false;

void OnSteamNetConnectionStatusChanged(SteamNetConnectionStatusChangedCallback_t* pInfo) {
    switch (pInfo->m_info.m_eState) {
        case k_ESteamNetworkingConnectionState_Connecting:
            std::cout << "[Server] Connection request from " << pInfo->m_info.m_szConnectionDescription << std::endl;
            pInterface->AcceptConnection(pInfo->m_hConn);
            pInterface->SetConnectionPollGroup(pInfo->m_hConn, hPollGroup);
            break;
        case k_ESteamNetworkingConnectionState_Connected:
            std::cout << "[Server] Client connected!" << std::endl;
            clientConn = pInfo->m_hConn;
            break;
        case k_ESteamNetworkingConnectionState_ClosedByPeer:
        case k_ESteamNetworkingConnectionState_ProblemDetectedLocally:
            std::cout << "[Server] Connection closed or problem detected." << std::endl;
            g_bQuit = true;
            break;
        default:
            break;
    }
}

void SendZipFile() {
    std::ifstream file("3dicons-png-dynamic-1.0.0.zip", std::ios::binary);
    if (!file) {
        std::cerr << "[Server] ❌ Failed to open ZIP file.\n";
        return;
    }

    std::vector<char> buffer(32 * 1024);  // 32KB chunks
    size_t totalSent = 0;
    int retries = 0;
    auto start = std::chrono::high_resolution_clock::now();

    while (file.read(buffer.data(), buffer.size()) || file.gcount() > 0) {
        size_t bytes = file.gcount();
        bool sent = false;
        retries = 0;

        while (!sent && retries < 500) {
            EResult result = pInterface->SendMessageToConnection(
                clientConn,
                buffer.data(),
                (uint32)bytes,
                k_nSteamNetworkingSend_Reliable,
                nullptr
            );

            if (result == k_EResultOK) {
                sent = true;
                totalSent += bytes;
                std::cout << "[Server] Sent " << bytes << " bytes | Total: " << totalSent << "\n";
                std::this_thread::sleep_for(std::chrono::milliseconds(1)); // throttle
            } else if (result == k_EResultLimitExceeded) {
                retries++;
                if (retries % 50 == 0) {
                    std::cout << "[Server] ⚠️ Buffer full. Retrying... #" << retries << "\n";
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                pInterface->RunCallbacks(); // help flush
            } else {
                std::cerr << "[Server] ❌ Send failed with error: " << result << "\n";
                g_bQuit = true;
                return;
            }
        }

        if (retries >= 500) {
            std::cerr << "[Server] ❌ Too many retries. Aborting send.\n";
            g_bQuit = true;
            return;
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    double seconds = std::chrono::duration<double>(end - start).count();
    double throughput = (totalSent * 8.0) / (seconds * 1e6);

    std::cout << "[Server] ✅ Sent file (" << totalSent << " bytes)\n";
    std::cout << "[Server] ⏱ Time: " << seconds << "s | 🚀 Throughput: " << throughput << " Mbps\n";
    g_bQuit = true;
}

void ServerLoop() {
    ISteamNetworkingMessage* pIncomingMsg = nullptr;

    while (!g_bQuit) {
        int numMsgs = pInterface->ReceiveMessagesOnPollGroup(hPollGroup, &pIncomingMsg, 1);
        if (numMsgs > 0 && pIncomingMsg) {
            std::string request(static_cast<char*>(pIncomingMsg->m_pData), pIncomingMsg->m_cbSize);
            pIncomingMsg->Release();

            if (request == "READY") {
                std::cout << "[Server] ✅ Client is ready. Waiting 1s before starting file transfer...\n";
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                SendZipFile();
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        pInterface->RunCallbacks();
    }
}

int main() {
    SteamDatagramErrMsg errMsg;
    if (!GameNetworkingSockets_Init(nullptr, errMsg)) {
        std::cerr << "Init failed: " << errMsg << "\n";
        return 1;
    }

    pInterface = SteamNetworkingSockets();
    hPollGroup = pInterface->CreatePollGroup();

    SteamNetworkingIPAddr addr;
    addr.Clear();
    addr.m_port = 12345;

    hListenSocket = pInterface->CreateListenSocketIP(addr, 0, nullptr);

    SteamNetworkingUtils()->SetGlobalCallback_SteamNetConnectionStatusChanged(OnSteamNetConnectionStatusChanged);
    SteamNetworkingUtils()->SetDebugOutputFunction(k_ESteamNetworkingSocketsDebugOutputType_Msg,
        [](ESteamNetworkingSocketsDebugOutputType, const char* msg) {
            std::cout << "[SNS DEBUG] " << msg << "\n";
        });

    std::cout << "SNS File Transfer server is running...\n";
    ServerLoop();

    pInterface->CloseListenSocket(hListenSocket);
    pInterface->DestroyPollGroup(hPollGroup);
    GameNetworkingSockets_Kill();
    return 0;
}



//PollIncomingMessages benöigt guck TCPServer.cpp und guck mal wo nicht gliech sind.
