#include <boost/asio.hpp>
#include <iostream>
#include <memory>
#include <thread>
#include <string>
#include <chrono>
 
using boost::asio::ip::tcp;

class Client : public std::enable_shared_from_this<Client>
{
public:

    Client(boost::asio::io_context& io_context,
           const tcp::resolver::results_type& endpoints)
        : socket_(io_context)
        , endpoints_(endpoints)
        , connected_(false)
    {}

    void start()
    {
        do_connect();
    }
 
    // Отправить координаты беспилотника на сервер.
    void send_message(const std::string& message)
    {
        if (!connected_)
        {
            std::cout << "[Client] Not yet connected to server.\n";
            return;
        }

        send_buffer_ = message;
 
        auto self(shared_from_this());
 
        boost::asio::async_write(
            socket_,
            boost::asio::buffer(send_buffer_),
            [this, self](boost::system::error_code ec, std::size_t )
            {
                if (!ec)
                {
                    std::cout << "[Client] Coordinates sent: "
                              << send_buffer_ << "\n";
                    do_read();
                }
                else
                {
                    std::cout << "[Client] Send error: "
                              << ec.message() << "\n";
                }
            }
        );
    }
 
    bool is_connected() const { return connected_; }
 
private:

    void do_connect()
    {

        auto self(shared_from_this());
 
        boost::asio::async_connect(
            socket_,
            endpoints_,
            [this, self](boost::system::error_code ec, tcp::endpoint ep)
            {
                if (!ec)
                {
                    connected_ = true;
                    std::cout << "[Client] Connected to server: " << ep << "\n";
                }
                else
                {
                    std::cout << "[Client] Connection error: "
                              << ec.message() << "\n";
                }
            }
        );
    }

    void do_read()
    {
        auto self(shared_from_this());
 
        socket_.async_read_some(
            boost::asio::buffer(data_, max_length),
            [this, self](boost::system::error_code ec, std::size_t length)
            {
                if (!ec)
                {
                    std::cout << "[Client] Echo from server: "
                              << std::string(data_, length) << "\n";
                }
                else
                {
                    std::cout << "[Client] Receive error: "
                              << ec.message() << "\n";
                }
            }
        );
    }
 
    tcp::socket socket_;
    tcp::resolver::results_type endpoints_;
    bool connected_;
    std::string send_buffer_;
 
    enum { max_length = 1024 };
    char data_[max_length]{};
};

int main()
{
    try
    {
        boost::asio::io_context io_context;
 
        tcp::resolver resolver(io_context);
        auto endpoints = resolver.resolve("127.0.0.1", "12345");

        auto client = std::make_shared<Client>(io_context, endpoints);

        client->start();

        std::thread io_thread([&io_context]()
        {
            io_context.run();
        });
 

        std::this_thread::sleep_for(std::chrono::milliseconds(300));
 
        std::cout << "\n=== Drone is ready ===\n";
        std::cout << "Enter coordinates (e.g.: 55.75,37.61)\n";
        std::cout << "Empty line to quit.\n\n";
 
        std::string message;
        while (true)
        {
            std::cout << "Coordinates: ";
            std::getline(std::cin, message);
 
            if (message.empty())
                break;
 
            client->send_message(message);
 
            // Пауза — даём время async_write и async_read
            // отработать в io_thread до следующего ввода
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
 
        io_context.stop();
        io_thread.join();
 
        std::cout << "[Client] Drone shut down.\n";
    }
    catch (std::exception& e)
    {
        std::cerr << "[Client] Fatal error: " << e.what() << "\n";
        return 1;
    }
 
    return 0;
}