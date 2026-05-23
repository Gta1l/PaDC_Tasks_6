#include <boost/asio.hpp>
#include <iostream>
#include <memory>
#include <thread>
#include <vector>
#include <string>
#include <atomic>

using boost::asio::ip::tcp;

std::atomic<int> global_message_count{0};


using StrandType = boost::asio::strand<boost::asio::io_context::executor_type>;


std::shared_ptr<StrandType> g_strand;

class Session : public std::enable_shared_from_this<Session>
{
public:

    explicit Session(tcp::socket socket)
        : socket_(std::move(socket))
    {}


    void start()
    {
        std::cout << "[Server] New drone connected: "
                  << socket_.remote_endpoint() << "\n";
        do_read();
    }

private:

    void do_read()
    {

        auto self(shared_from_this());

        socket_.async_read_some(
            boost::asio::buffer(data_, max_length),

            boost::asio::bind_executor(
                *g_strand,
                [this, self](boost::system::error_code ec, std::size_t length)
                {
                    if (!ec)
                    {
                        std::string msg(data_, length);

                        int count = ++global_message_count;

                        std::cout << "[Server] Received from "
                                  << socket_.remote_endpoint()
                                  << " : " << msg
                                  << "  (total messages: " << count << ")\n";

                        do_write(length);
                    }
                    else
                    {
                        std::cout << "[Server] Connection closed: "
                                  << ec.message() << "\n";
                    }
                }
            )
        );
    }


    void do_write(std::size_t length)
    {
        auto self(shared_from_this());

        boost::asio::async_write(
            socket_,
            boost::asio::buffer(data_, length),
            boost::asio::bind_executor(
                *g_strand,

                [this, self](boost::system::error_code ec, std::size_t)
                {
                    if (!ec)
                    {
                        do_read();
                    }
                }
            )
        );
    }

    tcp::socket socket_;


    enum { max_length = 1024 };
    char data_[max_length]{};
};


class Server
{
public:
    Server(boost::asio::io_context& io_context, short port)
        : acceptor_(io_context, tcp::endpoint(tcp::v4(), port))
    {
        std::cout << "[Server] Started on port " << port << "\n";
        do_accept();
    }

private:
    void do_accept()
    {

        acceptor_.async_accept(
            boost::asio::make_strand(acceptor_.get_executor()),
            [this](boost::system::error_code ec, tcp::socket socket)
            {
                if (!ec)
                {
                    // Создаём сессию и сразу запускаем
                    std::make_shared<Session>(std::move(socket))->start();
                }
                else
                {
                    std::cerr << "[Server] Accept error: " << ec.message() << "\n";
                }

                do_accept();
            }
        );
    }

    tcp::acceptor acceptor_;
};


int main()
{
    try
    {
        boost::asio::io_context io_context;


        g_strand = std::make_shared<StrandType>(
            io_context.get_executor()
        );


        Server server(io_context, 12345);


        const int num_threads = 4;
        std::vector<std::thread> threads;
        threads.reserve(num_threads);

        for (int i = 0; i < num_threads; ++i)
        {
            threads.emplace_back([&io_context]()
            {
                io_context.run();
            });
        }

        std::cout << "[Server] Running on " << num_threads
                  << " threads. Waiting for connections...\n";

        for (auto& t : threads)
        {
            t.join();
        }
    }
    catch (std::exception& e)
    {
        std::cerr << "[Server] Fatal error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
