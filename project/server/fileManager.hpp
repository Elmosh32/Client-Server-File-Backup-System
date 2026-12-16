#ifndef FILE_MANAGER_HPP
#define FILE_MANAGER_HPP

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

const std::string SERVER_DIR_PATH = "backup_storage/";

class FileManager {
   public:
    bool directoryExists(const std::string a_dir);
    void createDirectory(const std::string a_dir);
    bool isPathSafe(const std::string& a_path);
    std::vector<uint8_t> getUserFileList(uint32_t a_userId);
    std::vector<uint8_t> getUserFileContent(const std::string& a_filePath);
    bool deleteFile(const std::string& a_filePath);
};

#endif
