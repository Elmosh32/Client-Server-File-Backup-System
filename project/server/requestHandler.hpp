#ifndef REQUEST_HANDLER_HPP
#define REQUEST_HANDLER_HPP

#include <stdlib.h>

#include <boost/asio.hpp>
#include <cstdint>
#include <iostream>

#include "fileManager.hpp"

const int BUFFER_SIZE = 4096;
const int MAX_RANDOM_FILENAME_SIZE = 32;
// const auto ERROR_COLOR = system("Color 04");    // RED
// const auto SUCCESS_COLOR = system("Color 01");  // BLUE

// black        30         40
// red          31         41
// green        32         42
// yellow       33         43
// blue         34         44
// magenta      35         45
// cyan         36         46
// white        37         47

enum class RequestCode : uint8_t {
    SAVE_FILE = 100,
    RETRIEVE_FILE = 200,
    DELETE_FILE = 201,
    LIST_FILES = 202
};

enum class ResponseStatus : uint16_t {
    FILE_RESTORED = 210,
    FILE_LIST_SENT = 211,
    FILE_OPERATION_SUCCESS = 212,
    FILE_NOT_FOUND = 1001,
    CLIENT_HAS_NO_FILES = 1002,
    SERVER_ERROR = 1003
};

enum class FieldSize : size_t {
    USER_ID = 4,
    VERSION = 1,
    OP = 1,
    NAME_LEN = 2,
    FILE_SIZE = 4,
    STATUS = 2
};

struct Header {
    uint32_t m_userId;
    uint8_t m_version;
    uint8_t m_opCode;
    uint16_t m_nameLen;
    std::string m_filename;
};

class RequestHandler {
   public:
    RequestHandler(boost::asio::ip::tcp::socket a_socket) : m_socket(std::move(a_socket)) {}
    void handleRequest();

   private:
    void sendResponse(uint8_t a_version, ResponseStatus a_status, const std::string& a_filename = "", const std::vector<uint8_t>& a_fileData = {});
    void handleListFilesRequest(uint32_t a_userId, uint8_t a_version);
    void handleSaveRequest(uint32_t a_userId, uint8_t a_version, const std::string& a_filename);
    void handleRestoreRequest(uint32_t a_userId, uint8_t a_version, const std::string& a_filename);
    void handleDeleteRequest(uint32_t a_userId, uint8_t a_version, const std::string& a_filename);

   private:
    boost::asio::ip::tcp::socket m_socket;
    FileManager m_fileManager;
};

Header getHeader(boost::asio::ip::tcp::socket& a_socket);
uint32_t getPayloadSize(boost::asio::ip::tcp::socket& a_socket);
std::string generateRandomName();

#endif