#ifndef SERVER_HPP
#define SERVER_HPP

#include "requestHandler.hpp"

const int PORT = 50160;
const std::string IP = "127.0.0.1";

class Server {
   public:
    Server();
    void acceptClientConnection();

   private:
    boost::asio::io_context m_io;
    boost::asio::ip::tcp::acceptor m_acceptor;
};

#endif
