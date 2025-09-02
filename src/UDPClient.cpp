#include <boost/asio.hpp>
#include <iostream>
#include <string>
#include <chrono>
#include <vector>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <thread>

using boost::asio::ip::udp;

int main() {
    try {
        const size_t DATA_SIZE = 100 * 1024 * 1024; // 100MB
        const int correct_guess = 42;

        std::srand(static_cast<unsigned int>(std::time(nullptr)));

        auto program_start = std::chrono::high_resolution_clock::now();
        boost::asio::io_context io_context;
        udp::resolver resolver(io_context);
        auto endpoints = resolver.resolve("130.149.221.219", "12345");
        udp::endpoint server_endpoint = *endpoints.begin();
        udp::socket socket(io_context);
        socket.open(udp::v4());

        auto socket_ready_time = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> startup_latency = socket_ready_time - program_start;
        std::cout << "✅ Socket ready. (Startup latency: " << startup_latency.count() << " sec)\n";
        std::cout << "[🔢] Client-side fixed correct guess: " << correct_guess << "\n";

        char reply[1024];
        udp::endpoint sender_endpoint;
        std::vector<std::pair<int, double>> rtt_records;

        // 使用阻塞模式猜数字，避免错误
        socket.non_blocking(false);

        // 前 34 次随机错猜
        for (int i = 1; i <= 34; ++i) {
            int wrong_guess = (correct_guess <= 50)
                                ? std::rand() % (correct_guess - 1) + 1
                                : std::rand() % (100 - correct_guess) + correct_guess + 1;

            std::string guess = std::to_string(wrong_guess);
            auto send_time = std::chrono::high_resolution_clock::now();
            socket.send_to(boost::asio::buffer(guess), server_endpoint);

            size_t reply_length = socket.receive_from(boost::asio::buffer(reply, 1024), sender_endpoint);
            auto recv_time = std::chrono::high_resolution_clock::now();

            std::string response(reply, reply_length);
            double rtt = std::chrono::duration<double>(recv_time - send_time).count();
            rtt_records.emplace_back(i, rtt);

            std::cout << "[Guess " << i << "] Response: " << response << " | RTT: " << rtt << " s\n";
        }

        // 第 35 次猜中
        std::string final_guess = std::to_string(correct_guess);
        auto send_time = std::chrono::high_resolution_clock::now();
        socket.send_to(boost::asio::buffer(final_guess), server_endpoint);

        size_t reply_length = socket.receive_from(boost::asio::buffer(reply, 1024), sender_endpoint);
        auto recv_time = std::chrono::high_resolution_clock::now();

        std::string response(reply, reply_length);
        double rtt = std::chrono::duration<double>(recv_time - send_time).count();
        rtt_records.emplace_back(35, rtt);

        std::cout << "[Guess 35] Response: " << response << " | RTT: " << rtt << " s\n";
        std::cout << "[🎯] Correct guess sent. Proceeding to 100MB transfer...\n";

        // 非阻塞接收 100MB 数据
        std::cout << "[📥] Receiving 100MB data...\n";
        socket.non_blocking(true);

        std::vector<char> buffer(4096);
        size_t total_received = 0;
        auto start = std::chrono::high_resolution_clock::now();
        auto last_packet_time = start;

        while (total_received < DATA_SIZE) {
            boost::system::error_code ec;
            size_t len = socket.receive_from(boost::asio::buffer(buffer), sender_endpoint, 0, ec);

            if (!ec && len > 0) {
                total_received += len;
                last_packet_time = std::chrono::high_resolution_clock::now();
            } else if (ec == boost::asio::error::would_block || ec == boost::asio::error::try_again) {
                auto now = std::chrono::high_resolution_clock::now();
                double idle = std::chrono::duration<double>(now - last_packet_time).count();
                if (idle > 2.0) {
                    std::cout << "[⏳] No data received for 2 seconds. Ending receive loop.\n";
                    break;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            } else {
                std::cerr << "[❌] receive_from error: " << ec.message() << "\n";
                break;
            }
        }

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed = end - start;
        double throughput = (DATA_SIZE * 8.0 / 1e6) / elapsed.count();

        std::cout << "\n[✔] Received " << total_received / (1024 * 1024) << " MB\n";
        std::cout << "⏱ Flow Completion Time: " << elapsed.count() << " s\n";
        std::cout << "🚀 Throughput: " << throughput << " Mbps\n";

        // 写入 CSV 文件
        std::ofstream file("udp_guessing_results.csv");
        file << "GuessNumber,RTT(s)\n";
        for (const auto& [guess, rtt] : rtt_records)
            file << guess << "," << rtt << "\n";

        file << "StartupLatency," << startup_latency.count() << "\n";
        file << "FlowCompletionTime," << elapsed.count() << "\n";
        file << "Throughput(Mbps)," << throughput << "\n";
        file.close();

        std::cout << "[📄] Saved to udp_guessing_results.csv\n";

    } catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
    }
    return 0;
}





//Flow Completion Time: 23.8574 seconds.

//Sent 100MB in 0.972535 seconds.

//Throughput: 862.551 Mbps


//Socket ready. (Startup latency: 0.000093654 sec)
//Enter your guess (1-100): 56
//Response: Too high!
//🕒 RTT for this guess: 0.115125 sec
//Enter your guess (1-100): 25
//Response: Too high!
//🕒 RTT for this guess: 0.125944 sec
//Enter your guess (1-100): 13
//Response: Too low!
//🕒 RTT for this guess: 0.185746 sec
//Enter your guess (1-100): 16
//Response: Too high!
//🕒 RTT for this guess: 0.186079 sec
//Enter your guess (1-100): 15
//Response: Correct! The secret number was 15
//🕒 RTT for this guess: 0.0988044 sec



