
#include "server.hpp"

#include <fstream>
#include <iostream>
#include <thread>
#include <vector>

// server constructor- Initializes the server by creating the server socket,
// binding it to the specified IP address and port, and starting to listen for connections.
Server::Server()
    : m_io(),
      m_acceptor(m_io)
{
    FileManager fileManager;
    fileManager.createDirectory(SERVER_DIR_PATH);
    if (!fileManager.directoryExists(SERVER_DIR_PATH))
    {
        std::cerr << "Failed to create " << SERVER_DIR_PATH << " directory" << std::endl
                  << std::endl;
        exit(1);
    }

    boost::asio::ip::tcp::endpoint endpoint(boost::asio::ip::make_address(IP), PORT);
    m_acceptor.open(endpoint.protocol());
    m_acceptor.bind(endpoint);
    m_acceptor.listen();

    std::cout << "Server is listening on " << IP << ":" << PORT << "..." << std::endl
              << std::endl;

    acceptClientConnection();
    m_io.run();
}

void Server::acceptClientConnection()
{
    while (true)
    {
        auto socket = std::make_shared<boost::asio::ip::tcp::socket>(m_io);

        try
        {
            m_acceptor.accept(*socket);

            std::cout << "New connection from " << socket->remote_endpoint().address().to_string() << ":" << socket->remote_endpoint().port()
                      << std::endl;
            std::thread([this, socket]()
                        {
                RequestHandler handler(std::move(*socket));
                handler.handleRequest(); })
                .detach();
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error accepting connection: " << e.what() << std::endl;
        }
    }
}

int main()
{
    Server server;

    return 0;
}