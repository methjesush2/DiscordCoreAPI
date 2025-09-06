#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <random>

namespace dvr {
    namespace utils {

        // String utilities
        std::string trim(const std::string& str);
        std::string toLower(const std::string& str);
        std::string toUpper(const std::string& str);
        std::vector<std::string> split(const std::string& str, char delimiter);
        std::string join(const std::vector<std::string>& strings, const std::string& delimiter);
        bool startsWith(const std::string& str, const std::string& prefix);
        bool endsWith(const std::string& str, const std::string& suffix);
        std::string replace(const std::string& str, const std::string& from, const std::string& to);

        // URL encoding/decoding
        std::string urlEncode(const std::string& str);
        std::string urlDecode(const std::string& str);

        // Base64 encoding/decoding
        std::string base64Encode(const std::vector<uint8_t>& data);
        std::vector<uint8_t> base64Decode(const std::string& encoded);

        // Time utilities
        std::string formatTimestamp(const std::chrono::system_clock::time_point& timePoint, 
                                   const std::string& format = "%Y-%m-%d %H:%M:%S");
        std::chrono::system_clock::time_point parseTimestamp(const std::string& timestamp, 
                                                           const std::string& format = "%Y-%m-%d %H:%M:%S");
        std::string getISOTimestamp(const std::chrono::system_clock::time_point& timePoint = 
                                   std::chrono::system_clock::now());

        // File utilities
        bool fileExists(const std::string& path);
        bool directoryExists(const std::string& path);
        bool createDirectory(const std::string& path);
        bool createDirectories(const std::string& path);
        std::string readFile(const std::string& path);
        bool writeFile(const std::string& path, const std::string& content);
        std::vector<std::string> listFiles(const std::string& directory, const std::string& extension = "");
        uint64_t getFileSize(const std::string& path);
        bool deleteFile(const std::string& path);
        std::string getFileExtension(const std::string& path);
        std::string getFileName(const std::string& path);
        std::string getDirectoryName(const std::string& path);

        // Random utilities
        std::string generateRandomString(size_t length, bool alphanumeric = true);
        std::string generateUUID();
        int generateRandomInt(int min, int max);

        // Hash utilities
        std::string sha256(const std::string& data);
        std::string md5(const std::string& data);

        // Network utilities
        bool isValidIPAddress(const std::string& ip);
        bool isValidPort(int port);
        std::string getLocalIPAddress();

        // Audio utilities
        bool isValidAudioFormat(const std::string& format);
        std::string getAudioMimeType(const std::string& format);
        uint32_t calculateAudioDuration(uint64_t fileSize, uint32_t sampleRate, 
                                       uint16_t channels, uint16_t bitDepth);

        // JSON utilities
        std::string escapeJsonString(const std::string& str);
        std::string unescapeJsonString(const std::string& str);

        // Validation utilities
        bool isValidDiscordSnowflake(const std::string& snowflake);
        bool isValidEmail(const std::string& email);
        bool isValidUrl(const std::string& url);

        // System utilities
        std::string getEnvironmentVariable(const std::string& name, const std::string& defaultValue = "");
        bool setEnvironmentVariable(const std::string& name, const std::string& value);
        std::string getExecutablePath();
        std::string getCurrentWorkingDirectory();

    } // namespace utils
} // namespace dvr