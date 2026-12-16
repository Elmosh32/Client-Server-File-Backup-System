#include "fileManager.hpp"

bool FileManager::directoryExists(const std::string a_dir) {
    return std::filesystem::exists(a_dir);
}

// Creates a directory if it does not exist.
void FileManager::createDirectory(const std::string a_dir) {
    if (!directoryExists(a_dir)) {
        std::filesystem::create_directories(a_dir);
    }
}

// Checks if the given path is safe to use,
// it does not contain any ".." components that could lead to accessing files outside the intended directory.
bool FileManager::isPathSafe(const std::string& a_path) {
    if (a_path.find("..") != std::string::npos) {
        return false;
    }

    return true;
}

// Returns a list of files in the user's directory backup.
std::vector<uint8_t> FileManager::getUserFileList(uint32_t a_userId) {
    std::vector<uint8_t> userSavedFiles;
    std::string userDir = SERVER_DIR_PATH + std::to_string(a_userId);

    if (!directoryExists(userDir)) {
        return userSavedFiles;
    }

    for (const auto& file : std::filesystem::directory_iterator(userDir)) {
        auto fileName = file.path().filename().string();
        userSavedFiles.insert(userSavedFiles.end(), fileName.begin(), fileName.end());
        userSavedFiles.push_back('\n');
    }

    return userSavedFiles;
}

// Returns the contents of a file from the specified path.
std::vector<uint8_t> FileManager::getUserFileContent(const std::string& a_filePath) {
    std::vector<uint8_t> fileContent;

    std::ifstream file(a_filePath, std::ios::binary);
    if (file.is_open()) {
        fileContent = std::vector<uint8_t>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        file.close();
    }

    return fileContent;
}

bool FileManager::deleteFile(const std::string& a_filePath) {
    return std::remove(a_filePath.c_str()) == 0;
}
