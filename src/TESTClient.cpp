// tcp_client.cpp
#include <boost/asio.hpp>
#include <iostream>
#include <string>
#include <chrono>
#include <vector>
#include <fstream>
#include <cstdlib>
#include <ctime>

using boost::asio::ip::tcp;

int main() {
    try {
        const size_t DATA_SIZE = 100 * 1024 * 1024; // 100MB
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        int secret_number = 42;

        auto program_start = std::chrono::high_resolution_clock::now();

        boost::asio::io_context io_context;
        tcp::resolver resolver(io_context);
        auto endpoints = resolver.resolve("130.149.221.219", "12345");
        tcp::socket socket(io_context);
        boost::asio::connect(socket, endpoints);

        auto connected_time = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> connect_latency = connected_time - program_start;
        std::cout << "✅ Connected to server. (Startup latency: " << connect_latency.count() << " sec)\n";
        std::cout << "[🔢] Secret number (client-side): " << secret_number << "\n";

        std::vector<std::pair<int, double>> rtt_records;

        for (int i = 1; i <= 34; ++i) {
            int wrong_guess;
            if (secret_number <= 50)
                wrong_guess = std::rand() % (secret_number - 1) + 1;
            else
                wrong_guess = std::rand() % (100 - secret_number) + secret_number + 1;

            std::string guess = std::to_string(wrong_guess) + "\n";
            auto send_time = std::chrono::high_resolution_clock::now();
            boost::asio::write(socket, boost::asio::buffer(guess));

            boost::asio::streambuf buffer;
            boost::asio::read_until(socket, buffer, "\n");
            std::istream is(&buffer);
            std::string response;
            std::getline(is, response);
            auto recv_time = std::chrono::high_resolution_clock::now();

            double rtt = std::chrono::duration<double>(recv_time - send_time).count();
            rtt_records.emplace_back(i, rtt);

            std::cout << "[Guess " << i << "] Server says: " << response << " | RTT: " << rtt << " s\n";
        }

        // Final guess
        std::string final_guess = std::to_string(secret_number) + "\n";
        auto send_time = std::chrono::high_resolution_clock::now();
        boost::asio::write(socket, boost::asio::buffer(final_guess));

        boost::asio::streambuf buffer;
        boost::asio::read_until(socket, buffer, "\n");
        std::istream is(&buffer);
        std::string response;
        std::getline(is, response);
        auto recv_time = std::chrono::high_resolution_clock::now();

        double rtt = std::chrono::duration<double>(recv_time - send_time).count();
        rtt_records.emplace_back(35, rtt);

        std::cout << "[Guess 35] Server says: " << response << " | RTT: " << rtt << " s\n";
        std::cout << "[🎯] Final correct guess sent. Proceeding to data transfer...\n";

        // Receive 100MB
        std::cout << "[📥] Ready to receive 100MB...\n";
        std::vector<char> data(DATA_SIZE);
        auto start_recv = std::chrono::high_resolution_clock::now();
        size_t total_received = 0;

        while (total_received < DATA_SIZE) {
            boost::system::error_code ec;
            size_t bytes = socket.read_some(boost::asio::buffer(&data[total_received], DATA_SIZE - total_received), ec);
            if (ec == boost::asio::error::eof) {
                std::cerr << "⚠ Server closed connection (EOF)\n";
                break;
            } else if (ec) {
                throw boost::system::system_error(ec);
            }
            total_received += bytes;
        }

        auto end_recv = std::chrono::high_resolution_clock::now();
        double seconds = std::chrono::duration<double>(end_recv - start_recv).count();
        double throughput_mbps = (total_received * 8.0 / 1e6) / seconds;

        std::cout << "\n[✔] " << total_received / (1024 * 1024) << "MB Received\n";
        std::cout << "⏱ Flow Completion Time: " << seconds << " s\n";
        std::cout << "🚀 Throughput: " << throughput_mbps << " Mbps\n";

        // Save CSV
        std::ofstream csv_file("tcp_guessing_results.csv");
        if (!csv_file.is_open()) {
            std::cerr << "[❌] Failed to open CSV file for writing.\n";
            return 1;
        }

        csv_file << "GuessNumber,RTT(s)\n";
        for (const auto& [guess, rtt] : rtt_records) {
            csv_file << guess << "," << rtt << "\n";
        }

        csv_file << "StartupLatency," << connect_latency.count() << "\n";
        csv_file << "FlowCompletionTime," << seconds << "\n";
        csv_file << "Throughput(Mbps)," << throughput_mbps << "\n";
        csv_file.close();

        std::cout << "[📄] Data saved to tcp_guessing_results.csv\n";

    } catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
    }

    return 0;
}



//sudo tc qdisc add dev wlp2s0 root netem delay 100ms loss 2% rate 10mbit:  for setting the qidsc
//sudo tc qdisc del dev wlp2s0 root: for deleting qdisc

//#!/bin/bash

//# 这个脚本会创建两个network namespace，配置veth对，设置IP，qdisc，并启动TCP Server和Client进程。

//set -e  # 有错误时退出

//# 1. 清理旧的 namespace
//sudo ip netns del clientns 2>/dev/null || true
//sudo ip netns del serverns 2>/dev/null || true

//# 2. 创建新的 namespace
//sudo ip netns add clientns
//sudo ip netns add serverns

//# 3. 创建veth虚拟网卡对
//sudo ip link add veth-client type veth peer name veth-server

//# 4. 分配veth到namespace
//sudo ip link set veth-client netns clientns
//sudo ip link set veth-server netns serverns

//# 5. 配置IP地址
//sudo ip netns exec clientns ip addr add 10.200.1.1/24 dev veth-client
//sudo ip netns exec serverns ip addr add 10.200.1.2/24 dev veth-server

//# 6. 启动接口
//sudo ip netns exec clientns ip link set dev veth-client up
//sudo ip netns exec serverns ip link set dev veth-server up

//# 7. 设置 loopback
//sudo ip netns exec clientns ip link set lo up
//sudo ip netns exec serverns ip link set lo up

//# 8. 加入qdisc模拟网络限制（可调节）
//echo "[+] Applying qdisc to simulate latency/loss/bandwidth..."
//sudo ip netns exec clientns tc qdisc add dev veth-client root netem delay 80ms loss 1% rate 5mbit

//# 9. 编译你的TCP程序（假设已写好）
//echo "[+] Compiling..."
//g++ -o tcp_server tcp_server.cpp -lboost_system -pthread
//g++ -o tcp_client tcp_client.cpp -lboost_system -pthread

//# 10. 启动 server
//sudo ip netns exec serverns ./tcp_server &
//sleep 1

//# 11. 启动 client
//sudo ip netns exec clientns ./tcp_client

//# 12. 清理qdisc 和 namespace（可选）
//# sudo ip netns del clientns
//# sudo ip netns del serverns

// messen RTT für verbindungsaufbau wie lange braucht es von anfang der verbindung bis erst mal wann bekommt den ersten antwort
//(viele sachen können gemesst werden kann versuchen)      korriegieren: jetzt ist wielange bruacht wenn ich etwas eingebe. aber es ghet nicht , 
//sondern wie lange braucht der Verbindungsaufbau,also nach ich etwas eingebe bis der antwort kommt.

//Connected to server. (Startup latency: 0.207986 sec)
//Enter your guess (1-100): 45
//Server says: Too low!
//RTT Latency: 0.146849 seconds
//🚀 Time from start to first response: 2.66601 sec
//Enter your guess (1-100): 85
//Server says: Too high
//RTT Latency: 0.0483094 seconds
//⏱ Time between first and second response: 2.98074 sec
//Enter your guess (1-100): 65
//Server says: Too low!
//RTT Latency: 0.1186 seconds
//Enter your guess (1-100): 75
//Server says: Too high!
//RTT Latency: 0.150408 seconds
//Enter your guess (1-100): 72
//Server says: Too high!
//RTT Latency: 0.13569 seconds
//Enter your guess (1-100): 70
//Server says: Too high!
//RTT Latency: 0.0998193 seconds
//Enter your guess (1-100): 68
//Server says: Correct!
//RTT Latency: 0.173023 seconds
//[📥] Received 100MB
//⏱ Flow Completion Time: 3.5406 s
//🚀 Throughput: 236.926 Mbps
//[✔] 100MB Sent
//⏱ Flow Completion Time: 3.45418 s
//🚀 Throughput: 242.854 Mbps


//new:
//Connected to server. (Startup latency: 0.205036 sec)
//Enter your guess (1-100): 45
//Server says: Too low!
//🕒 RTT for this guess: 0.0312222 seconds
//Enter your guess (1-100): 58
//Server says: Too low!
//🕒 RTT for this guess: 0.15828 seconds
//Enter your guess (1-100): 56
//Server says: Too low!
//🕒 RTT for this guess: 0.134726 seconds
//Enter your guess (1-100): 68
//Server says: Too high!
//🕒 RTT for this guess: 0.172293 seconds
//Enter your guess (1-100): 69
//Server says: Too high!
//🕒 RTT for this guess: 0.119363 seconds
//Enter your guess (1-100): 57
//Server says: Too low!
//🕒 RTT for this guess: 0.0381568 seconds
//Enter your guess (1-100): 59
//Server says: Correct!
//🕒 RTT for this guess: 0.170229 seconds


//⏱ Flow Completion Time: 3.51998 s

//🚀 Throughput: 238.314 Mbps

