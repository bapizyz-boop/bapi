// #include <boost/asio.hpp>
// #include <iostream>
// #include <string>
// #include <chrono>
// #include <thread>
// #include <atomic>
// #include <vector>
// #include <mutex>
// #include <cstdlib>

// using boost::asio::ip::tcp;

// std::atomic<bool> keep_pinging{true};
// std::mutex print_mutex;

// void ping_loop(tcp::socket& socket) {
//     std::vector<double> rtts;
//     std::srand(static_cast<unsigned int>(std::time(nullptr))); // for random length

//     int ping_id = 0;

//     while (keep_pinging) {
//         int payload_len = 50 + (std::rand() % 51);  // 50–100 bytes
//         std::string payload(payload_len - 5, 'x');  // "PING" + "\n" = 5 bytes
//         std::string ping_msg = "PING" + payload + "\n";

//         auto send_time = std::chrono::high_resolution_clock::now();

//         try {
//             boost::asio::write(socket, boost::asio::buffer(ping_msg));

//             boost::asio::streambuf response;
//             boost::asio::read_until(socket, response, "\n");
//             auto recv_time = std::chrono::high_resolution_clock::now();

//             std::chrono::duration<double, std::milli> rtt = recv_time - send_time;
//             rtts.push_back(rtt.count());

//             {
//                 std::lock_guard<std::mutex> lock(print_mutex);
//                 std::cout << "[Ping " << ping_id++ << "] RTT: " << rtt.count() << " ms (Size: " << payload_len << " bytes)" << std::endl;
//             }
//         } catch (...) {
//             std::lock_guard<std::mutex> lock(print_mutex);
//             std::cerr << "[PingThread Exception] Ping failed or server closed connection.\n";
//             break;
//         }

//         std::this_thread::sleep_for(std::chrono::milliseconds(50));
//     }

//     // Print summary
//     double total = 0;
//     for (double t : rtts) total += t;
//     if (!rtts.empty()) {
//         std::cout << "\n[Ping Summary] Count: " << rtts.size()
//                   << ", Avg RTT: " << (total / rtts.size()) << " ms\n";
//     }
// }

// int main() {
//     try {
//         boost::asio::io_context io_context;
//         tcp::resolver resolver(io_context);
//         auto endpoints = resolver.resolve("130.149.221.219", "12345");  // Replace with your server IP
//         tcp::socket socket(io_context);
//         boost::asio::connect(socket, endpoints);

//         // Inform the server we want to use ping mode
//         boost::asio::write(socket, boost::asio::buffer("PING\n"));
//         std::cout << "Connected to server (ping mode).\n";

//         std::thread ping_thread(ping_loop, std::ref(socket));

//         std::cout << "Press ENTER to stop...\n";
//         std::cin.get();  // Wait for ENTER to exit
//         keep_pinging = false;

//         ping_thread.join();
//     } catch (std::exception& e) {
//         std::cerr << "Exception: " << e.what() << "\n";
//     }

//     return 0;
// }

#include <boost/asio.hpp>
#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>

using boost::asio::ip::tcp;

void download_file(const std::string& host, const std::string& port, const std::string& output_file) {
    try {
        boost::asio::io_context io_context;

        tcp::resolver resolver(io_context);
        auto endpoints = resolver.resolve(host, port);
        tcp::socket socket(io_context);
        boost::asio::connect(socket, endpoints);

        std::cout << "[Client] Connected to server. Starting to receive file...\n";

        std::ofstream outfile(output_file, std::ios::binary);
        if (!outfile) {
            std::cerr << "❌ Could not create output file.\n";
            return;
        }

        std::vector<char> buffer(8192);  // 8KB buffer
        size_t total_received = 0;
        auto start = std::chrono::high_resolution_clock::now();

        boost::system::error_code ec;
        while (true) {
            size_t bytes = socket.read_some(boost::asio::buffer(buffer), ec);
            if (ec == boost::asio::error::eof) {
                break;  // Connection closed cleanly
            } else if (ec) {
                throw boost::system::system_error(ec);
            }
            outfile.write(buffer.data(), bytes);
            total_received += bytes;
        }

        auto end = std::chrono::high_resolution_clock::now();
        double seconds = std::chrono::duration<double>(end - start).count();
        double throughput_mbps = (total_received * 8.0) / (seconds * 1e6);

        std::cout << "\n[✔] File received (" << total_received << " bytes)\n";
        std::cout << "⏱ Time: " << seconds << " s | 🚀 Throughput: " << throughput_mbps << " Mbps\n";

        socket.close();
        outfile.close();
    } catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
    }
}

int main() {
    std::string host = "130.149.221.219";  // Replace with your server IP
    std::string port = "12345";
    std::string output_file = "received_3dicons.zip";

    download_file(host, port, output_file);
    return 0;
 }                              //[✔] File sent (1358121652 bytes)
// ⏱ Time: 41.2016 s | 🚀 Throughput: 263.703 Mbps



//shicken nur die PAckete ohne 100mb schicken und spiel. random datei genengieren 1GB(groß) richtig etwas 1 gb und dann lass 3 tcp udp sns lesen. guck mal wie lange sie bruachen. 
//Enter your guess (1-100): [Ping] RTT: 233.328 ms
//[Ping] RTT: 154.011 ms
//[Ping] RTT: 154.544 ms
//[Ping] RTT: 124.594 ms
//[Ping] RTT: 82.8107 ms
//[Ping] RTT: 153.696 ms
//[Ping] RTT: 154.422 ms
//[Ping] RTT: 155.658 ms
//[Ping] RTT: 64.735 ms
//[Ping] RTT: 140.704 ms
//[Ping] RTT: 154.577 ms
//4[Ping] RTT: 154.757 ms
//5
//[Ping] RTT: 152.702 ms
//Server says: Too high!
//[Guess RTT] Latency: 0.0260129 seconds
//Enter your guess (1-100): [Ping] RTT: 258.624 ms
//[Ping] RTT: 44.0931 ms
//[Ping] RTT: 60.3079 ms
//[Ping] RTT: 134.251 ms
//[Ping] RTT: 83.1313 ms
//[Ping] RTT: 46.5477 ms
//[Ping] RTT: 57.6352 ms
//[Ping] RTT: 115.083 ms
//[Ping] RTT: 80.3683 ms
//[Ping] RTT: 256.639 ms
//[Ping] RTT: 154.581 ms
//[Ping] RTT: 154.001 ms
//[Ping] RTT: 154.481 ms
//[Ping] RTT: 154.568 ms
//2[Ping] RTT: 154.253 ms
//3[Ping] RTT: 155.025 ms

//[Ping] RTT: 124.333 ms
//Server says: Too high!
//[Guess RTT] Latency: 0.112418 seconds
//Enter your guess (1-100): [Ping] RTT: 83.2531 ms
//[Ping] RTT: 152.957 ms
//[Ping] RTT: 154.963 ms
//[Ping] RTT: 42.2259 ms
//[Ping] RTT: 73.2364 ms
//[Ping] RTT: 113.051 ms
//[Ping] RTT: 93.3838 ms
//[Ping] RTT: 142.85 ms
//[Ping] RTT: 142.402 ms
//[Ping] RTT: 64.7565 ms
//[Ping] RTT: 48.1082 ms
//2[Ping] RTT: 128.528 ms
//0[Ping] RTT: 184.119 ms

//[Ping] RTT: 124.502 ms
//Server says: Too high!
//[Guess RTT] Latency: 0.171211 seconds
//Enter your guess (1-100): [Ping] RTT: 83.2166 ms
//[Ping] RTT: 153.614 ms
//[Ping] RTT: 226.821 ms
//[Ping] RTT: 184.544 ms
//[Ping] RTT: 124.354 ms
//[Ping] RTT: 82.8386 ms
//15[Ping] RTT: 124.854 ms

//[Ping] RTT: 82.3497 ms
//Server says: Too high!
//[Guess RTT] Latency: 0.0231674 seconds
//Enter your guess (1-100): [Ping] RTT: 154.175 ms
//[Ping] RTT: 153.523 ms
//[Ping] RTT: 153.936 ms
//[Ping] RTT: 154.483 ms
//[Ping] RTT: 564.331 ms
//[Ping] RTT: 63.1995 ms
//[Ping] RTT: 143.274 ms
//1[Ping] RTT: 153.985 ms
//2[Ping] RTT: 154.365 ms
//[Ping] RTT: 154.636 ms
//[Ping] RTT: 154.624 ms
//[Ping] RTT: 154.665 ms
//[Ping] RTT: 135.175 ms
//[Ping] RTT: 82.6817 ms
//[Ping] RTT: 143.201 ms

//[Ping] RTT: 124.285 ms
//Server says: Too high!
//[Guess RTT] Latency: 0.122087 seconds
//Enter your guess (1-100): [Ping] RTT: 49.0535 ms
//[Ping] RTT: 187.606 ms
//[Ping] RTT: 154.484 ms
//[Ping] RTT: 154.256 ms
//[Ping] RTT: 155.425 ms
//[Ping] RTT: 153.565 ms
//[Ping] RTT: 125.078 ms
//[Ping] RTT: 184.075 ms
//5[Ping] RTT: 153.957 ms

//[Ping] RTT: 125.157 ms
//Server says: Too low!
//[Guess RTT] Latency: 0.161835 seconds
//Enter your guess (1-100): [Ping] RTT: 183.817 ms
//[Ping] RTT: 48.6993 ms
//[Ping] RTT: 140.986 ms
//[Ping] RTT: 80.4745 ms
//[Ping] RTT: 142.84 ms
//[Ping] RTT: 154.463 ms
//8[Ping] RTT: 124.539 ms
//[Ping] RTT: 93.5698 ms

//Server says: Too low!
//[Guess RTT] Latency: 0.185721 seconds
//Enter your guess (1-100): [Ping] RTT: 142.651 ms
//[Ping] RTT: 154.493 ms
//[Ping] RTT: 154.809 ms
//[Ping] RTT: 107.661 ms
//[Ping] RTT: 200.907 ms
//9[Ping] RTT: 154.369 ms

//[Ping] RTT: 124.597 ms
//Server says: Too low!
//[Guess RTT] Latency: 0.171984 seconds
//Enter your guess (1-100): [Ping] RTT: 83.2215 ms
//[Ping] RTT: 153.363 ms
//[Ping] RTT: 154.25 ms
//[Ping] RTT: 136.011 ms
//[Ping] RTT: 82.3316 ms
//[Ping] RTT: 112.672 ms
//[Ping] RTT: 93.4596 ms
//1[Ping] RTT: 130.492 ms
//1[Ping] RTT: 64.6985 ms

//[Ping] RTT: 126.304 ms
//Server says: Correct!
//[Guess RTT] Latency: 0.0981277 seconds
//[Ping] RTT: 153.13 ms

//[Ping Summary] Count: 104, Avg RTT: 135.244 ms

//📥 Received 100MB
//⏱ Flow Completion Time: 3.74647 s
//🚀 Throughput: 223.907 Mbps
