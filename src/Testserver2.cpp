// #include <boost/asio.hpp>
// #include <iostream>
// #include <string>
// #include <thread>
// #include <memory>

// using boost::asio::ip::tcp;

// void handle_ping(std::shared_ptr<tcp::socket> sock) {
//     try {
//         boost::asio::streambuf buf;
//         std::istream is(&buf);

//         while (true) {
//             boost::asio::read_until(*sock, buf, "\n");
//             std::string ping_msg;
//             std::getline(is, ping_msg);

//             if (ping_msg.rfind("PING", 0) == 0) {
//                 boost::asio::write(*sock, boost::asio::buffer("PONG\n"));
//             } else {
//                 std::cerr << "[Server] Unexpected message: " << ping_msg << std::endl;
//             }
//         }
//     } catch (std::exception& e) {
//         std::cerr << "[PingThread Exception] " << e.what() << std::endl;
//     }
// }

// void start_server(unsigned short port) {
//     boost::asio::io_context io_context;
//     tcp::acceptor acceptor(io_context, tcp::endpoint(tcp::v4(), port));

//     std::cout << "[Server] Running on port " << port << "...\n";

//     while (true) {
//         auto sock = std::make_shared<tcp::socket>(io_context);
//         acceptor.accept(*sock);
//         std::cout << "[Server] New connection received.\n";

//         boost::asio::streambuf buf;
//         boost::asio::read_until(*sock, buf, "\n");
//         std::istream is(&buf);
//         std::string mode;
//         std::getline(is, mode);

//         if (mode == "PING") {
//             std::cout << "[Server] Entering PING mode for this client.\n";
//             std::thread(handle_ping, sock).detach();
//         } else {
//             std::cerr << "[Server] Unsupported mode: " << mode << std::endl;
//         }
//     }
// }

// int main() {
//     try {
//         start_server(12345);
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

void start_server(unsigned short port) {
    boost::asio::io_context io_context;
    tcp::acceptor acceptor(io_context, tcp::endpoint(tcp::v4(), port));

    std::cout << "[Server] Running on port " << port << "...\n";

    tcp::socket socket(io_context);
    acceptor.accept(socket);
    std::cout << "[✅] Client connected! Starting file transfer...\n";

    // Open the file
    std::ifstream file("3dicons-png-dynamic-1.0.0.zip", std::ios::binary);
    if (!file) {
        std::cerr << "❌ Could not open file.\n";
        return;
    }

    std::vector<char> buffer(8192);  // 8KB buffer
    size_t total_sent = 0;
    auto start = std::chrono::high_resolution_clock::now();

    while (file) {
        file.read(buffer.data(), buffer.size());
        std::streamsize bytes_read = file.gcount();
        if (bytes_read > 0) {
            boost::asio::write(socket, boost::asio::buffer(buffer.data(), bytes_read));
            total_sent += bytes_read;
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    double seconds = std::chrono::duration<double>(end - start).count();
    double throughput_mbps = (total_sent * 8.0) / (seconds * 1e6);

    std::cout << "\n[✔] File sent (" << total_sent << " bytes)\n";
    std::cout << "⏱ Time: " << seconds << " s | 🚀 Throughput: " << throughput_mbps << " Mbps\n";

    socket.close();
}

int main() {
    try {
        start_server(12345);
    } catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
    }
    return 0;
}


//[Ping 0] RTT: 409.148 ms (Size: 97 bytes)
//[Ping 1] RTT: 154.707 ms (Size: 58 bytes)
//[Ping 2] RTT: 154.073 ms (Size: 82 bytes)
//[Ping 3] RTT: 227.171 ms (Size: 89 bytes)
//[Ping 4] RTT: 184.225 ms (Size: 73 bytes)
//[Ping 5] RTT: 126.072 ms (Size: 97 bytes)
//[Ping 6] RTT: 130.941 ms (Size: 84 bytes)
//[Ping 7] RTT: 110.526 ms (Size: 100 bytes)
//[Ping 8] RTT: 56.8326 ms (Size: 75 bytes)
//[Ping 9] RTT: 143.483 ms (Size: 69 bytes)
//[Ping 10] RTT: 124.23 ms (Size: 53 bytes)
//[Ping 11] RTT: 93.6024 ms (Size: 54 bytes)
//[Ping 12] RTT: 143.12 ms (Size: 53 bytes)
//[Ping 13] RTT: 154.083 ms (Size: 67 bytes)
//[Ping 14] RTT: 48.6912 ms (Size: 94 bytes)
//[Ping 15] RTT: 230.846 ms (Size: 72 bytes)
//[Ping 16] RTT: 184.19 ms (Size: 50 bytes)
//[Ping 17] RTT: 154.675 ms (Size: 72 bytes)
//[Ping 18] RTT: 154.111 ms (Size: 73 bytes)
//[Ping 19] RTT: 125.276 ms (Size: 77 bytes)
//[Ping 20] RTT: 183.559 ms (Size: 61 bytes)
//[Ping 21] RTT: 156.605 ms (Size: 98 bytes)
//[Ping 22] RTT: 69.0798 ms (Size: 87 bytes)
//[Ping 23] RTT: 83.3538 ms (Size: 78 bytes)
//[Ping 24] RTT: 110.804 ms (Size: 89 bytes)
//[Ping 25] RTT: 112.883 ms (Size: 76 bytes)
//[Ping 26] RTT: 65.442 ms (Size: 95 bytes)
//[Ping 27] RTT: 200.908 ms (Size: 99 bytes)
//[Ping 28] RTT: 111.747 ms (Size: 50 bytes)
//[Ping 29] RTT: 51.0204 ms (Size: 93 bytes)
//[Ping 30] RTT: 114.775 ms (Size: 60 bytes)
//[Ping 31] RTT: 84.1748 ms (Size: 97 bytes)
