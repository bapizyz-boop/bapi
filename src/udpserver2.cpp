// #include <boost/asio.hpp>
// #include <iostream>
// #include <string>

// using boost::asio::ip::udp;

// int main() {
//     boost::asio::io_context io_context;
//     udp::socket socket(io_context, udp::endpoint(udp::v4(), 12345));
//     std::cout << "🟢 UDP PING Server running on port 12345...\n";

//     char recv_buffer[2048];
//     udp::endpoint client_endpoint;

//     while (true) {
//         size_t len = socket.receive_from(boost::asio::buffer(recv_buffer), client_endpoint);
//         std::string msg(recv_buffer, len);

//         if (msg.rfind("PING", 0) == 0) {
//             std::string pong = "PONG";
//             socket.send_to(boost::asio::buffer(pong), client_endpoint);
//             std::cout << "[PING] Received from " << client_endpoint << " | Responded with PONG\n";
//         } else {
//             std::string error = "Invalid PING format.";
//             socket.send_to(boost::asio::buffer(error), client_endpoint);
//         }
//     }

//     return 0;
// }
// udp_file_server.cpp
#include <boost/asio.hpp>
#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>

using boost::asio::ip::udp;

void start_server(unsigned short port) {
    boost::asio::io_context io_context;
    udp::socket socket(io_context, udp::endpoint(udp::v4(), port));
    std::cout << "[Server] UDP server running on port " << port << "...\n";

    char recv_buffer[2048];
    udp::endpoint client_endpoint;

    // Wait for any message to detect the client
    size_t len = socket.receive_from(boost::asio::buffer(recv_buffer), client_endpoint);
    std::cout << "[Server] Received initial contact from client.\n";

    // Load file
    std::ifstream file("3dicons-png-dynamic-1.0.0.zip", std::ios::binary);
    if (!file) {
        std::cerr << "❌ Could not open file.\n";
        return;
    }

    std::vector<char> buffer(8192);
    size_t total_sent = 0;
    auto start = std::chrono::high_resolution_clock::now();

    while (file) {
        file.read(buffer.data(), buffer.size());
        std::streamsize bytes_read = file.gcount();
        if (bytes_read > 0) {
            socket.send_to(boost::asio::buffer(buffer.data(), bytes_read), client_endpoint);
            total_sent += bytes_read;
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    double seconds = std::chrono::duration<double>(end - start).count();
    double throughput_mbps = total_sent * 8.0 / (seconds * 1e6);

    std::cout << "\n[✔] Sent file (" << total_sent << " bytes)\n";
    std::cout << "⏱ Time: " << seconds << " s | 🚀 Throughput: " << throughput_mbps << " Mbps\n";
}

int main() {
    try {
        start_server(12345);
    } catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
    }
    return 0;
}


//🔵 PING client running. Press Enter to stop...
//[PING] RTT: 151.338 ms, Packet size: 57 bytes
//[PING] RTT: 154.448 ms, Packet size: 75 bytes
//[PING] RTT: 152.694 ms, Packet size: 84 bytes
//[PING] RTT: 53.4192 ms, Packet size: 66 bytes
//[PING] RTT: 154.691 ms, Packet size: 71 bytes
//[PING] RTT: 65.2094 ms, Packet size: 75 bytes
//[PING] RTT: 141.376 ms, Packet size: 77 bytes
//[PING] RTT: 154.331 ms, Packet size: 82 bytes
//[PING] RTT: 154.232 ms, Packet size: 82 bytes
//[PING] RTT: 154.573 ms, Packet size: 85 bytes
//[PING] RTT: 154.612 ms, Packet size: 89 bytes
//[PING] RTT: 185.549 ms, Packet size: 72 bytes
//[PING] RTT: 124.076 ms, Packet size: 65 bytes
//[PING] RTT: 90.5075 ms, Packet size: 93 bytes
//[PING] RTT: 115.49 ms, Packet size: 87 bytes
//[PING] RTT: 154.496 ms, Packet size: 53 bytes
//[PING] RTT: 69.6566 ms, Packet size: 65 bytes
//[PING] RTT: 136.945 ms, Packet size: 88 bytes
//[PING] RTT: 154.741 ms, Packet size: 70 bytes
//[PING] RTT: 152.252 ms, Packet size: 83 bytes
//[PING] RTT: 76.7441 ms, Packet size: 84 bytes
//[PING] RTT: 131.519 ms, Packet size: 62 bytes
//[PING] RTT: 154.521 ms, Packet size: 86 bytes
//[PING] RTT: 154.354 ms, Packet size: 63 bytes
//[PING] RTT: 154.407 ms, Packet size: 78 bytes
//[PING] RTT: 53.1037 ms, Packet size: 61 bytes
//[PING] RTT: 153.687 ms, Packet size: 76 bytes
//[PING] RTT: 154.837 ms, Packet size: 68 bytes

//[PING] RTT: 154.366 ms, Packet size: 94 bytes

//[Summary] Total Pings: 29, Avg RTT: 133.179 ms
