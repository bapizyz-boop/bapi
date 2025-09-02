#include <boost/asio.hpp>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <string>
#include <chrono>
#include <vector>

using boost::asio::ip::udp;

const size_t DATA_SIZE = 100 * 1024 * 1024;  // 100MB

int main() {
    try {
        unsigned short port = 12345;
        boost::asio::io_context io_context;

        udp::socket socket(io_context, udp::endpoint(udp::v4(), port));
        std::cout << "Server is running on port " << port << "..." << std::endl;

        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        int secretNumber = 42;
        std::cout << "Secret number generated." << std::endl;

        char data[1024];
        udp::endpoint sender_endpoint;
        auto start_time = std::chrono::high_resolution_clock::now();

        while (true) {
            size_t length = socket.receive_from(boost::asio::buffer(data, 1024), sender_endpoint);
            data[length] = '\0';
            std::string msg(data);
            int guess = std::atoi(data);
            std::string response;

            if (guess > secretNumber) {
                response = "Too high!";
            } else if (guess < secretNumber) {
                response = "Too low!";
            } else if (msg == "Correct!") {
                break;
            } else {
                response = "Correct! The secret number was " + std::to_string(secretNumber);
                socket.send_to(boost::asio::buffer(response), sender_endpoint);
                auto end_time = std::chrono::high_resolution_clock::now();
                std::chrono::duration<double> elapsed = end_time - start_time;
                std::cout << "Flow Completion Time: " << elapsed.count() << " seconds.\n";

                // Start 100MB data transmission
                std::vector<char> bigData(DATA_SIZE, 'A');
                size_t sent = 0;
                auto send_start = std::chrono::high_resolution_clock::now();

                while (sent < DATA_SIZE) {
                    size_t chunk_size = std::min((size_t)1024, DATA_SIZE - sent);
                    socket.send_to(boost::asio::buffer(&bigData[sent], chunk_size), sender_endpoint);
                    sent += chunk_size;
                }

                auto send_end = std::chrono::high_resolution_clock::now();
                std::chrono::duration<double> send_duration = send_end - send_start;
                double throughput_mbps = (DATA_SIZE * 8) / (send_duration.count() * 1000000.0);
                std::cout << "Sent 100MB in " << send_duration.count() << " seconds.\n";
                std::cout << "Throughput: " << throughput_mbps << " Mbps\n";
                break;
            }
            socket.send_to(boost::asio::buffer(response), sender_endpoint);
        }
    } catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
    }
    return 0;
}


