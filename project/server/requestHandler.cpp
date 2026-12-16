#include "requestHandler.hpp"

void RequestHandler::handleRequest() {
    try {
        // Reads the header from the socket
        // (the header includes the user id, version, request code and sometimes filename length, and filename)
        auto header = getHeader(m_socket);

        switch (header.m_opCode) {
            case static_cast<uint8_t>(RequestCode::LIST_FILES):
                handleListFilesRequest(header.m_userId, header.m_version);
                break;
            case static_cast<uint8_t>(RequestCode::SAVE_FILE):
                handleSaveRequest(header.m_userId, header.m_version, header.m_filename);
                break;
            case static_cast<uint8_t>(RequestCode::RETRIEVE_FILE):
                handleRestoreRequest(header.m_userId, header.m_version, header.m_filename);
                break;
            case static_cast<uint8_t>(RequestCode::DELETE_FILE):
                handleDeleteRequest(header.m_userId, header.m_version, header.m_filename);
                break;

            default:
                sendResponse(header.m_version, ResponseStatus::SERVER_ERROR);
                break;
        }

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl
                  << std::endl;
    }
}

// Sends the response to the client
void RequestHandler::sendResponse(uint8_t a_version, ResponseStatus a_status, const std::string& a_filename, const std::vector<uint8_t>& a_fileData) {
    try {
        std::vector<uint8_t> response;
        auto appendToResponse = [&](const void* data, size_t size) {
            response.insert(response.end(), static_cast<const uint8_t*>(data), static_cast<const uint8_t*>(data) + size);
        };

        appendToResponse(&a_version, sizeof(a_version));
        appendToResponse(&a_status, sizeof(a_status));

        // If the filename is not empty, append the filename length and filename to the response
        // Used on save and delete operations
        if (!a_filename.empty()) {
            uint16_t nameLen = static_cast<uint16_t>(a_filename.length());
            appendToResponse(&nameLen, sizeof(nameLen));
            appendToResponse(a_filename.data(), nameLen);
        }

        // If the file data is not empty, append the file size and file data to the response
        // Used on retrieve operation to send the file content, and on list files operation to send the list of files
        if (!a_fileData.empty()) {
            uint32_t fileSize = static_cast<uint32_t>(a_fileData.size());
            appendToResponse(&fileSize, sizeof(fileSize));
            appendToResponse(a_fileData.data(), a_fileData.size());
        }

        boost::asio::write(m_socket, boost::asio::buffer(response));

    } catch (std::exception& e) {
        std::cerr << "Error in handling request: " << e.what() << std::endl
                  << std::endl;
    }
}

// Sends the list of files in the user's directory backup
void RequestHandler::handleListFilesRequest(uint32_t a_userId, uint8_t a_version) {
    try {
        std::vector<uint8_t> userSavedFiles;
        // Generate a random filename for the client backup list file
        std::string fileName = generateRandomName();
        userSavedFiles = m_fileManager.getUserFileList(a_userId);

        if (userSavedFiles.empty()) {
            std::cerr << "[ERROR] - handleListFilesRequest - No files found" << std::endl
                      << std::endl;
            sendResponse(a_version, ResponseStatus::CLIENT_HAS_NO_FILES);
        } else {
            std::cout << "[SUCCESS] - handleListFilesRequest - User file list sent" << std::endl
                      << std::endl;
            sendResponse(a_version, ResponseStatus::FILE_LIST_SENT, fileName, userSavedFiles);
        }

    } catch (const std::exception& e) {
        std::cerr << "handleListFilesRequest error: " << e.what() << std::endl
                  << std::endl;

        sendResponse(a_version, ResponseStatus::SERVER_ERROR);
    }
}

// Saves the file to the user's directory backup
void RequestHandler::handleSaveRequest(uint32_t a_userId, uint8_t a_version, const std::string& a_filename) {
    try {
        uint32_t size = getPayloadSize(m_socket);
        std::string userDir = SERVER_DIR_PATH + std::to_string(a_userId);
        std::string filePath = userDir + "/" + a_filename;

        if (!size || !m_fileManager.isPathSafe(filePath)) {
            std::cerr << "[ERROR] - handleSaveRequest - Invalid file size or path" << std::endl
                      << std::endl;
            sendResponse(a_version, ResponseStatus::SERVER_ERROR);
            return;
        }

        // Create the user's directory if it doesn't exist
        m_fileManager.createDirectory(userDir);
        if (!m_fileManager.directoryExists(userDir)) {
            std::cerr << "[ERROR] - handleSaveRequest - User directory creation failed" << std::endl
                      << std::endl;
            sendResponse(a_version, ResponseStatus::SERVER_ERROR);
            return;
        }

        // Save the content (payload) of client's file to the server
        // The file is saved in user's directory backup
        std::vector<uint8_t> payloadBuffer(BUFFER_SIZE);
        std::ofstream file(filePath, std::ios::binary);
        size_t payload = 0;
        while (payload < size) {
            size_t recvSize = m_socket.read_some(boost::asio::buffer(payloadBuffer));
            if (recvSize == 0) break;
            file.write(reinterpret_cast<const char*>(payloadBuffer.data()), recvSize);

            payload += recvSize;
        }
        file.close();

        std::cout << "[SUCCESS] - handleSaveRequest - File saved" << std::endl
                  << std::endl;
        sendResponse(a_version, ResponseStatus::FILE_OPERATION_SUCCESS, a_filename);
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] - handleSaveRequest - " << e.what() << std::endl
                  << std::endl;
        sendResponse(a_version, ResponseStatus::SERVER_ERROR);
    }
}

// Retrieves a file from the user's directory and sends it back to the client.
void RequestHandler::handleRestoreRequest(uint32_t a_userId, uint8_t a_version, const std::string& a_filename) {
    try {
        std::vector<uint8_t> file;
        std::string filePath = SERVER_DIR_PATH + std::to_string(a_userId) + "/" + a_filename;

        if (!m_fileManager.isPathSafe(filePath)) {
            std::cerr << "[ERROR] -  handleRestoreRequest - Invalid file path" << std::endl
                      << std::endl;
            sendResponse(a_version, ResponseStatus::SERVER_ERROR);
            return;
        }

        file = m_fileManager.getUserFileContent(filePath);
        if (!file.empty()) {
            std::cout << "[SUCCESS] - handleRestoreRequest - File restored" << std::endl
                      << std::endl;
            sendResponse(a_version, ResponseStatus::FILE_RESTORED, a_filename, file);
            return;
        }

        std::cerr << "[ERROR] -  handleRestoreRequest - File not found" << std::endl
                  << std::endl;
        sendResponse(a_version, ResponseStatus::FILE_NOT_FOUND);
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] - handleRestoreRequest - " << e.what() << std::endl
                  << std::endl;
        sendResponse(a_version, ResponseStatus::SERVER_ERROR);
    }
}

// Deletes the file from the user's directory backup
void RequestHandler::handleDeleteRequest(uint32_t a_userId, uint8_t a_version, const std::string& a_filename) {
    try {
        std::string filePath = SERVER_DIR_PATH + std::to_string(a_userId) + "/" + a_filename;

        if (!m_fileManager.isPathSafe(filePath)) {
            std::cerr << "[ERROR] - handleDeleteRequest - Invalid file path" << std::endl
                      << std::endl;
            sendResponse(a_version, ResponseStatus::SERVER_ERROR);
            return;
        }

        if (m_fileManager.deleteFile(filePath)) {
            std::cout << "[SUCCESS] - handleDeleteRequest - File deleted" << std::endl
                      << std::endl;
            sendResponse(a_version, ResponseStatus::FILE_OPERATION_SUCCESS, a_filename);
            return;
        }

        std::cerr << "[ERROR] - handleDeleteRequest - File not found" << std::endl
                  << std::endl;
        sendResponse(a_version, ResponseStatus::FILE_NOT_FOUND);

    } catch (const std::exception& e) {
        std::cerr << "[ERROR] - handleDeleteRequest - " << e.what() << std::endl
                  << std::endl;
        sendResponse(a_version, ResponseStatus::SERVER_ERROR);
    }
}

// Reads the header from the socket
Header getHeader(boost::asio::ip::tcp::socket& a_socket) {
    Header header = {};
    boost::asio::streambuf headerBuffer;

    boost::asio::read(a_socket, headerBuffer, boost::asio::transfer_exactly(static_cast<int>(FieldSize::USER_ID) + static_cast<int>(FieldSize::VERSION) + static_cast<int>(FieldSize::OP)));
    std::istream headerStream(&headerBuffer);
    headerStream.read(reinterpret_cast<char*>(&header.m_userId), sizeof(header.m_userId));
    headerStream.read(reinterpret_cast<char*>(&header.m_version), sizeof(header.m_version));
    headerStream.read(reinterpret_cast<char*>(&header.m_opCode), sizeof(header.m_opCode));

    // If the operation is not list files, read the filename length and filename
    // All other operations require a filename
    if (header.m_opCode != static_cast<uint8_t>(RequestCode::LIST_FILES)) {
        boost::asio::read(a_socket, headerBuffer, boost::asio::transfer_exactly(static_cast<int>(FieldSize::NAME_LEN)));

        headerStream.read(reinterpret_cast<char*>(&header.m_nameLen), sizeof(header.m_nameLen));

        if (header.m_nameLen > 0) {
            header.m_filename.resize(header.m_nameLen);
            boost::asio::read(a_socket, boost::asio::buffer(&header.m_filename[0], header.m_nameLen));
        }
    }

    return header;
}

// Reads the payload size from the socket
uint32_t getPayloadSize(boost::asio::ip::tcp::socket& a_socket) {
    uint32_t size;
    boost::asio::read(a_socket, boost::asio::buffer(&size, sizeof(size)));
    return size;
}

// Generates a random filename for the list files response
std::string generateRandomName() {
    const std::string characters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    std::string filename;
    std::srand(static_cast<unsigned>(std::time(nullptr)));  // Seed the random number generator
    for (int i = 0; i < MAX_RANDOM_FILENAME_SIZE; ++i) {
        filename += characters[rand() % characters.length()];
    }

    return filename;
}
