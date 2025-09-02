// #include <boost/asio.hpp>
// #include <iostream>
// #include <thread>
// #include <chrono>
// #include <atomic>
// #include <mutex>
// #include <vector>
// #include <string>
// #include <cstdlib>
// #include <ctime>

// using boost::asio::ip::udp;

// std::atomic<bool> keep_pinging{true};
// std::mutex cout_mutex;

// void ping_loop(udp::socket& socket, udp::endpoint server_endpoint) {
//     int ping_id = 0;
//     std::vector<double> rtts;
//     char recv_buffer[128];
//     udp::endpoint sender_endpoint;

//     while (keep_pinging) {
//         std::string ping_msg = "PING" + std::to_string(ping_id++);
//         int target_size = 50 + std::rand() % 51;
//         if (ping_msg.size() < target_size) ping_msg.append(target_size - ping_msg.size(), 'x');

//         auto send_time = std::chrono::high_resolution_clock::now();
//         socket.send_to(boost::asio::buffer(ping_msg), server_endpoint);

//         size_t len = socket.receive_from(boost::asio::buffer(recv_buffer), sender_endpoint);
//         auto recv_time = std::chrono::high_resolution_clock::now();

//         std::string reply(recv_buffer, len);
//         if (reply.find("PONG") != std::string::npos) {
//             std::chrono::duration<double, std::milli> rtt = recv_time - send_time;
//             rtts.push_back(rtt.count());

//             {
//                 std::lock_guard<std::mutex> lock(cout_mutex);
//                 std::cout << "[PING] RTT: " << rtt.count() << " ms, Packet size: " << ping_msg.size() << " bytes\n";
//             }
//         }

//         std::this_thread::sleep_for(std::chrono::milliseconds(50));
//     }

//     // Summary
//     double total = 0;
//     for (double t : rtts) total += t;
//     if (!rtts.empty()) {
//         std::cout << "\n[Summary] Total Pings: " << rtts.size()
//                   << ", Avg RTT: " << (total / rtts.size()) << " ms\n";
//     }
// }

// int main() {
//     std::srand(static_cast<unsigned>(std::time(nullptr)));

//     std::string server_ip = "130.149.221.219"; // Replace if needed
//     unsigned short port = 12345;

//     boost::asio::io_context io_context;
//     udp::socket socket(io_context);
//     socket.open(udp::v4());
//     udp::endpoint server_endpoint(boost::asio::ip::make_address(server_ip), port);

//     std::thread ping_thread(ping_loop, std::ref(socket), server_endpoint);

//     std::cout << "🔵 PING client running. Press Enter to stop...\n";
//     std::cin.get();
//     keep_pinging = false;

//     ping_thread.join();
//     return 0;
// }


// udp_file_client.cpp
#include <boost/asio.hpp>
#include <iostream>
#include <vector>
#include <chrono>

using boost::asio::ip::udp;

int main() {
    std::string server_ip = "130.149.221.219";  // Change if needed
    const size_t MAX_BYTES = 1024L * 1024 * 1024;  // 1GB

    boost::asio::io_context io_context;
    udp::socket socket(io_context);
    socket.open(udp::v4());

    udp::endpoint server_endpoint(boost::asio::ip::make_address(server_ip), 12345);

    // Send any message to notify server
    std::string msg = "HELLO";
    socket.send_to(boost::asio::buffer(msg), server_endpoint);

    std::vector<char> buffer(8192);
    size_t total_received = 0;
    udp::endpoint sender_endpoint;

    auto start = std::chrono::high_resolution_clock::now();

    while (total_received < MAX_BYTES) {
        size_t len = socket.receive_from(boost::asio::buffer(buffer), sender_endpoint);
        total_received += len;
    }

    auto end = std::chrono::high_resolution_clock::now();
    double seconds = std::chrono::duration<double>(end - start).count();
    double throughput_mbps = total_received * 8.0 / (seconds * 1e6);

    std::cout << "\n[✔] Received file: " << total_received << " bytes\n";
    std::cout << "⏱ Time: " << seconds << " s\n";
    std::cout << "🚀 Throughput: " << throughput_mbps << " Mbps\n";

    return 0;
}


//Enter your guess (1-100): [Ping] RTT: 74.4944 ms, Packet size: 70 bytes
//[Ping] RTT: 143.061 ms, Packet size: 72 bytes
//[Ping] RTT: 154.558 ms, Packet size: 98 bytes
//[Ping] RTT: 158.221 ms, Packet size: 50 bytes
//[Ping] RTT: 150.479 ms, Packet size: 63 bytes
//[Ping] RTT: 154.614 ms, Packet size: 85 bytes
//[Ping] RTT: 154.724 ms, Packet size: 99 bytes
//[Ping] RTT: 154.729 ms, Packet size: 77 bytes
//[Ping] RTT: 124.21 ms, Packet size: 71 bytes
//[Ping] RTT: 65.3737 ms, Packet size: 79 bytes
//4[Ping] RTT: 80.508 ms, Packet size: 58 bytes
//5[Ping] RTT: 114.769 ms, Packet size: 77 bytes
//[Ping] RTT: 91.4035 ms, Packet size: 75 bytes

//Server says: Too low!
//[Guess RTT] Latency: 0.137443 seconds
//Enter your guess (1-100): [Ping] RTT: 142.622 ms, Packet size: 72 bytes
//[Ping] RTT: 154.625 ms, Packet size: 99 bytes
//[Ping] RTT: 154.794 ms, Packet size: 68 bytes
//[Ping] RTT: 154.684 ms, Packet size: 81 bytes
//[Ping] RTT: 153.955 ms, Packet size: 57 bytes
//[Ping] RTT: 154.593 ms, Packet size: 95 bytes
//[Ping] RTT: 154.555 ms, Packet size: 76 bytes
//[Ping] RTT: 154.708 ms, Packet size: 65 bytes
//[Ping] RTT: 154.063 ms, Packet size: 62 bytes
//[Ping] RTT: 154.702 ms, Packet size: 76 bytes
//[Ping] RTT: 154.512 ms, Packet size: 81 bytes
////[Ping] RTT: 154.418 ms, Packet size: 58 bytes
//7[Ping] RTT: 41.8964 ms, Packet size: 82 bytes
//[Ping] RTT: 73.7635 ms, Packet size: 99 bytes
//5[Ping] RTT: 143.421 ms, Packet size: 68 bytes

//[Ping] RTT: 124.159 ms, Packet size: 98 bytes
//Server says: Too high!
//[Guess RTT] Latency: 0.107902 seconds
//Enter your guess (1-100): [Ping] RTT: 154.716 ms, Packet size: 72 bytes
//[Ping] RTT: 93.2488 ms, Packet size: 65 bytes
//[Ping] RTT: 142.741 ms, Packet size: 67 bytes
//[Ping] RTT: 154.808 ms, Packet size: 94 bytes
//[Ping] RTT: 154.478 ms, Packet size: 87 bytes
//7[Ping] RTT: 154.522 ms, Packet size: 92 bytes
//[Ping] RTT: 154.522 ms, Packet size: 56 bytes
//0[Ping] RTT: 154.871 ms, Packet size: 71 bytes
//[Ping] RTT: 154.626 ms, Packet size: 64 bytes

//Server says: Correct!
//[Guess RTT] Latency: 0.046729 seconds

//[Ping Summary] Count: 38, Avg RTT: 135.925 ms
//[New Client] 95.90.235.235:18166, Secret = 70



//[✔] 100MB sent to 95.90.235.235:18168

//⏱ Flow Completion Time: 2.16531 s

//🚀 Throughput: 387.409 Mbps
