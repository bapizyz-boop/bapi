// tcp_server.cpp
#include <boost/asio.hpp>
#include <iostream>
#include <string>
#include <chrono>
#include <vector>
#include <thread>

using boost::asio::ip::tcp;

const size_t DATA_SIZE = 100 * 1024 * 1024; // 100MB

void start_server(unsigned short port) {
    boost::asio::io_context io_context;
    tcp::acceptor acceptor(io_context, tcp::endpoint(tcp::v4(), port));
    std::cout << "[🔌] Server is running on port " << port << "...\n";

    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    int secret_number = 42; // must match client

    std::cout << "[🎯] Secret number is: " << secret_number << "\n";

    tcp::socket socket(io_context);
    acceptor.accept(socket);
    std::cout << "[✅] Client connected!\n";

    std::string guess_str, response;
    boost::asio::streambuf buffer;
    std::istream is(&buffer);

    while (true) {
        boost::asio::read_until(socket, buffer, "\n");
        std::getline(is, guess_str);

        if (guess_str.empty()) continue;

        try {
            int guess = std::stoi(guess_str);
            if (guess > secret_number) response = "Too high!\n";
            else if (guess < secret_number) response = "Too low!\n";
            else {
                response = "Correct!\n";
                boost::asio::write(socket, boost::asio::buffer(response));
                std::cout << "[🏁] Client guessed correctly. Starting 100MB data transfer...\n";
                break;
            }
        } catch (...) {
            response = "Invalid input. Please enter a number.\n";
        }

        boost::asio::write(socket, boost::asio::buffer(response));
    }

    // Send 100MB
    std::vector<char> data(DATA_SIZE, 'A');
    auto start_time = std::chrono::high_resolution_clock::now();

    size_t total_sent = 0;
    while (total_sent < DATA_SIZE) {
        size_t bytes = socket.write_some(boost::asio::buffer(&data[total_sent], DATA_SIZE - total_sent));
        total_sent += bytes;
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    double seconds = std::chrono::duration<double>(end_time - start_time).count();
    double throughput_mbps = (DATA_SIZE * 8.0 / 1e6) / seconds;

    std::cout << "\n[✔] 100MB Sent\n";
    std::cout << "⏱ Flow Completion Time: " << seconds << " s\n";
    std::cout << "🚀 Throughput: " << throughput_mbps << " Mbps\n";

    // Graceful shutdown
    boost::system::error_code ec;
    socket.shutdown(tcp::socket::shutdown_send, ec);
    std::this_thread::sleep_for(std::chrono::seconds(1)); // Let client finish reading
    socket.close();
}

int main() {
    try {
        start_server(12345);
    } catch (std::exception& e) {
        std::cerr << "[❌] Exception: " << e.what() << "\n";
    }
    return 0;
}

// TCP,UDP,SNS. jede 30 werten latency gucken. mit automatisch guessing game. in csv datei oder json datei speichern. und dann plots machen. 