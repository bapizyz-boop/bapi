#include <steam/steamnetworkingsockets.h>
#include <steam/isteamnetworkingutils.h>
#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <chrono>
#include <fstream>
#include <queue>
#include <vector>
#include <cstdlib>
#include <atomic>
#include <algorithm>

std::mutex timing_mutex;
std::queue<std::chrono::high_resolution_clock::time_point> sendTimes;
std::vector<std::pair<int, double>> rtt_records;
std::atomic<bool> receivingData{false};

size_t totalBytesSent = 0;
size_t totalBytesReceived = 0;
const size_t DATA_SIZE = 100 * 1024 * 1024;

// --- Batch-drain receive loop to keep ACKs flowing ---
void ReceiveDataThread(ISteamNetworkingSockets* pInterface, HSteamNetConnection hConn) {
    const int MAX_BATCH = 32;
    size_t totalReceived = 0;
    auto data_start = std::chrono::high_resolution_clock::now();

    while (receivingData && totalReceived < DATA_SIZE) {
        ISteamNetworkingMessage* msgs[MAX_BATCH] = {};
        int n = pInterface->ReceiveMessagesOnConnection(hConn, msgs, MAX_BATCH);

        if (n > 0) {
            for (int i = 0; i < n; ++i) {
                totalReceived += msgs[i]->m_cbSize;
                totalBytesReceived += msgs[i]->m_cbSize;
                msgs[i]->Release();
            }
            continue; // keep draining
        } else if (n < 0) {
            std::cerr << "[❌] Error receiving messages.\n";
            break;
        } else {
            pInterface->RunCallbacks(); // FIX: use sockets interface
            std::this_thread::sleep_for(std::chrono::microseconds(200));
        }
    }

    receivingData = false;
    auto data_end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> data_duration = data_end - data_start;
    double throughput = (DATA_SIZE * 8.0 / 1e6) / data_duration.count();
    std::cout << "\n✔ Received 100MB\n";
    std::cout << "⏱ Data Receive Time: " << data_duration.count() << " s\n";
    std::cout << "🚀 Throughput: " << throughput << " Mbps\n";
}

int main() {
    SteamDatagramErrMsg errMsg;
    if (!GameNetworkingSockets_Init(nullptr, errMsg)) {
        std::cerr << "Init failed: " << errMsg << "\n";
        return 1;
    }

    ISteamNetworkingSockets* pInterface = SteamNetworkingSockets();
    SteamNetworkingIPAddr serverAddr;
    serverAddr.Clear();

    // ⚠️ Set your server IP here (example: 0x8295DDDB == 130.149.221.219), port 12345
    serverAddr.SetIPv4(0x8295DDDB, 12345);

    auto program_start = std::chrono::high_resolution_clock::now();
    HSteamNetConnection hConn = pInterface->ConnectByIPAddress(serverAddr, 0, nullptr);
    if (hConn == k_HSteamNetConnection_Invalid) {
        std::cerr << "Connection failed\n";
        return 1;
    }

    SteamNetConnectionInfo_t info;
    while (true) {
        pInterface->GetConnectionInfo(hConn, &info);
        if (info.m_eState == k_ESteamNetworkingConnectionState_Connected) break;
        if (info.m_eState == k_ESteamNetworkingConnectionState_ProblemDetectedLocally ||
            info.m_eState == k_ESteamNetworkingConnectionState_ClosedByPeer) {
            std::cerr << "Connection failed\n";
            return 1;
        }
        pInterface->RunCallbacks(); // FIX
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    auto connected_time = std::chrono::high_resolution_clock::now();
    double startup_latency = std::chrono::duration<double>(connected_time - program_start).count();
    std::cout << "✅ Connected. Startup latency: " << startup_latency << " sec\n";

    // --- Number guessing (unchanged logic) ---
    int correct_guess = 42;
    for (int i = 1; i <= 34; ++i) {
        int wrong_guess = (correct_guess <= 50) ? (std::rand() % (correct_guess - 1) + 1)
                                               : (std::rand() % (100 - correct_guess) + correct_guess + 1);
        std::string guess = std::to_string(wrong_guess);
        auto send_time = std::chrono::high_resolution_clock::now();
        {
            std::lock_guard<std::mutex> lock(timing_mutex);
            sendTimes.push(send_time);
        }
        pInterface->SendMessageToConnection(hConn, guess.c_str(), (uint32)guess.size(), k_nSteamNetworkingSend_Reliable, nullptr);
        totalBytesSent += guess.size();
        pInterface->RunCallbacks(); // FIX
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    std::string final_guess = std::to_string(correct_guess);
    {
        auto send_time = std::chrono::high_resolution_clock::now();
        std::lock_guard<std::mutex> lock(timing_mutex);
        sendTimes.push(send_time);
    }
    pInterface->SendMessageToConnection(hConn, final_guess.c_str(), (uint32)final_guess.size(), k_nSteamNetworkingSend_Reliable, nullptr);
    totalBytesSent += final_guess.size();

    bool correctReceived = false;
    int guessIndex = 1;
    while (!correctReceived && guessIndex <= 35) {
        ISteamNetworkingMessage* pMsg = nullptr;
        int numMsgs = pInterface->ReceiveMessagesOnConnection(hConn, &pMsg, 1);
        if (numMsgs > 0 && pMsg) {
            auto recvTime = std::chrono::high_resolution_clock::now();
            std::chrono::high_resolution_clock::time_point sendTime;
            {
                std::lock_guard<std::mutex> lock(timing_mutex);
                if (!sendTimes.empty()) {
                    sendTime = sendTimes.front();
                    sendTimes.pop();
                }
            }
            std::string response(static_cast<char*>(pMsg->m_pData), pMsg->m_cbSize);
            double rtt = std::chrono::duration<double>(recvTime - sendTime).count();
            rtt_records.emplace_back(guessIndex, rtt);
            totalBytesReceived += pMsg->m_cbSize;
            std::cout << "[Guess " << guessIndex << "] Response: " << response << " | RTT: " << rtt << " s\n";

            if (response.find("Correct") != std::string::npos) {
                correctReceived = true;
            }
            guessIndex++;
            pMsg->Release();
        } else if (numMsgs < 0) {
            std::cerr << "[❌] Error receiving\n";
            break;
        } else {
            pInterface->RunCallbacks(); // FIX
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    // --- 100 MB receive (improved) ---
    std::cout << "[📥] Ready to receive 100MB data...\n";
    receivingData = true;
    std::thread receiverThread(ReceiveDataThread, pInterface, hConn);
    receiverThread.join();

    // Write CSV
    std::ofstream file("sns_results.csv");
    file << "GuessNumber,RTT(s)\n";
    for (const auto& [guess, rtt] : rtt_records) {
        file << guess << "," << rtt << "\n";
    }
    file << "StartupLatency," << startup_latency << "\n";
    file << "TotalBytesSent," << totalBytesSent << "\n";
    file << "TotalBytesReceived," << totalBytesReceived << "\n";
    file.close();
    std::cout << "[📄] Saved to sns_results.csv\n";

    pInterface->CloseConnection(hConn, 0, nullptr, false);
    GameNetworkingSockets_Kill();
    return 0;
}





//SteamNetworkingIPAddr serverAddr;
  //  serverAddr.Clear();
    //serverAddr.SetIPv4(0x8295DDDB, 12345);  // ⚠️ Replace with actual IP (e.g., 192.168.1.100)
    // IP: 0x8295DDDB = 130.149.221.219 (example)




// 
//Poll group created: 2147549184
//Server listening on port 12345
//Secret number is 9
//Connection request from #1991725410 UDP 95.90.235.235:18165
//Connection established with client.
//Received message: 45
// from client.
//Sending response to client: Too high!
//Received message: 85
// from client.
//Sending response to client: Too high!
//Received message: 25
// from client.
//Sending response to client: Too high!
//Received message: 20
// from client.
//Sending response to client: Too high!
//Received message: 15
// from client.
//Sending response to client: Too high!
//Received message: 10
// from client.
//Sending response to client: Too high!
//Received message: 3
// from client.
//Sending response to client: Too low!
//Received message: 5
// from client.
//Sending response to client: Too low!
//Received message: 8
// from client.
//Sending response to client: Too low!
//Received message: 9
// from client.
//Sending response to client: Correct!

//✅ Flow Completion Time: 32.3008 seconds.
//🚀 Throughput: 2.64542e-05 Mbps
//[SteamNet] Shutting down low level socket/threading support.
//Segmentation fault


//Client connecting to 130.149.221.219
//Enter your guess: 45
//Guess sent: 45
//Enter your guess: RTT Latency: 0.241775 seconds
//Received from server: Too high!
//🚀 Time from client start to first server response: 6.74525 seconds
//85
//Guess sent: 85
//Enter your guess: RTT Latency: 0.0810593 seconds
//Received from server: Too high!
//⏱️ Time between first and second server responses: 6.55543 seconds
//25
//Guess sent: 25
//Enter your guess: RTT Latency: 0.203706 seconds
//Received from server: Too high!
//20
//Guess sent: 20
//Enter your guess: RTT Latency: 0.0851081 seconds
//Received from server: Too high!
//15
//Guess sent: 15
//Enter your guess: RTT Latency: 0.171279 seconds
//Received from server: Too high!
//10
//Guess sent: 10
//Enter your guess: RTT Latency: 0.111044 seconds
//Received from server: Too high!
//3
//Guess sent: 3
//Enter your guess: RTT Latency: 0.0821783 seconds
//Received from server: Too low!
//5
//Guess sent: 5
//Enter your guess: RTT Latency: 0.089409 seconds
//Received from server: Too low!
//8
//Guess sent: 8
//Enter your guess: RTT Latency: 0.11563 seconds
//Received from server: Too low!
//9
//Guess sent: 9
//Enter your guess: RTT Latency: 0.128737 seconds
//Received from server: Correct!




//g++ -o SNSServer TCPServer.cpp     -I../include     -I../src     -L../build/bin     -Wl,-rpath=../build/bin     -lGameNetworkingSockets     -pthread

//./SNSServer



//✅ Connected to server. (Startup latency: 0.237697 sec)

//Enter your guess: 25

//Guess sent: 25
//Enter your guess: 🕒 RTT Latency: 0.157015 sec
//📩 Received from server: Too low!
//26
//Guess sent: 26
//Enter your guess: 🕒 RTT Latency: 0.14736 sec
//📩 Received from server: Too low!
//29
//Guess sent: 29
//Enter your guess: 🕒 RTT Latency: 0.105567 sec
//📩 Received from server: Too low!
//45
//Guess sent: 45
//Enter your guess: 🕒 RTT Latency: 0.0440841 sec
//📩 Received from server: Too high!
//44
//Guess sent: 44
//Enter your guess: 🕒 RTT Latency: 0.14017 sec
//📩 Received from server: Too high!
//42
//Guess sent: 42
//Enter your guess: 🕒 RTT Latency: 0.142312 sec
//📩 Received from server: Too high!
//41
//Guess sent: 41
//Enter your guess: 🕒 RTT Latency: 0.0468902 sec
//📩 Received from server: Correct!

//✅ Flow Completion Time: 24.8614 seconds.
//🚀 Throughput: 2.45501e-05 Mbps


















