#include "utils/Utils.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <filesystem>
#include <regex>
#include <openssl/sha.h>
#include <openssl/md5.h>
#include <openssl/evp.h>

namespace dvr {
    namespace utils {

        std::string trim(const std::string& str) {
            size_t start = str.find_first_not_of(" \t\n\r\f\v");
            if (start == std::string::npos) return "";
            size_t end = str.find_last_not_of(" \t\n\r\f\v");
            return str.substr(start, end - start + 1);
        }

        std::string toLower(const std::string& str) {
            std::string result = str;
            std::transform(result.begin(), result.end(), result.begin(), ::tolower);
            return result;
        }

        std::string toUpper(const std::string& str) {
            std::string result = str;
            std::transform(result.begin(), result.end(), result.begin(), ::toupper);
            return result;
        }

        std::vector<std::string> split(const std::string& str, char delimiter) {
            std::vector<std::string> tokens;
            std::stringstream ss(str);
            std::string token;
            while (std::getline(ss, token, delimiter)) {
                tokens.push_back(token);
            }
            return tokens;
        }

        std::string join(const std::vector<std::string>& strings, const std::string& delimiter) {
            if (strings.empty()) return "";
            
            std::ostringstream oss;
            oss << strings[0];
            for (size_t i = 1; i < strings.size(); ++i) {
                oss << delimiter << strings[i];
            }
            return oss.str();
        }

        bool startsWith(const std::string& str, const std::string& prefix) {
            return str.size() >= prefix.size() && 
                   str.compare(0, prefix.size(), prefix) == 0;
        }

        bool endsWith(const std::string& str, const std::string& suffix) {
            return str.size() >= suffix.size() && 
                   str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
        }

        std::string replace(const std::string& str, const std::string& from, const std::string& to) {
            std::string result = str;
            size_t pos = 0;
            while ((pos = result.find(from, pos)) != std::string::npos) {
                result.replace(pos, from.length(), to);
                pos += to.length();
            }
            return result;
        }

        std::string urlEncode(const std::string& str) {
            std::ostringstream encoded;
            encoded.fill('0');
            encoded << std::hex;

            for (char c : str) {
                if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
                    encoded << c;
                } else {
                    encoded << std::uppercase;
                    encoded << '%' << std::setw(2) << static_cast<int>(static_cast<unsigned char>(c));
                    encoded << std::nouppercase;
                }
            }

            return encoded.str();
        }

        std::string urlDecode(const std::string& str) {
            std::string decoded;
            for (size_t i = 0; i < str.length(); ++i) {
                if (str[i] == '%' && i + 2 < str.length()) {
                    int value;
                    std::istringstream is(str.substr(i + 1, 2));
                    if (is >> std::hex >> value) {
                        decoded += static_cast<char>(value);
                        i += 2;
                    } else {
                        decoded += str[i];
                    }
                } else if (str[i] == '+') {
                    decoded += ' ';
                } else {
                    decoded += str[i];
                }
            }
            return decoded;
        }

        std::string base64Encode(const std::vector<uint8_t>& data) {
            BIO* bio = BIO_new(BIO_s_mem());
            BIO* b64 = BIO_new(BIO_f_base64());
            BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
            bio = BIO_push(b64, bio);

            BIO_write(bio, data.data(), data.size());
            BIO_flush(bio);

            BUF_MEM* bufferPtr;
            BIO_get_mem_ptr(bio, &bufferPtr);
            std::string result(bufferPtr->data, bufferPtr->length);

            BIO_free_all(bio);
            return result;
        }

        std::vector<uint8_t> base64Decode(const std::string& encoded) {
            BIO* bio = BIO_new_mem_buf(encoded.c_str(), encoded.length());
            BIO* b64 = BIO_new(BIO_f_base64());
            BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
            bio = BIO_push(b64, bio);

            std::vector<uint8_t> result(encoded.length());
            int decodedLength = BIO_read(bio, result.data(), encoded.length());
            result.resize(decodedLength);

            BIO_free_all(bio);
            return result;
        }

        std::string formatTimestamp(const std::chrono::system_clock::time_point& timePoint, 
                                   const std::string& format) {
            auto time_t = std::chrono::system_clock::to_time_t(timePoint);
            std::ostringstream oss;
            oss << std::put_time(std::localtime(&time_t), format.c_str());
            return oss.str();
        }

        std::string getISOTimestamp(const std::chrono::system_clock::time_point& timePoint) {
            auto time_t = std::chrono::system_clock::to_time_t(timePoint);
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                timePoint.time_since_epoch()) % 1000;
            
            std::ostringstream oss;
            oss << std::put_time(std::gmtime(&time_t), "%Y-%m-%dT%H:%M:%S");
            oss << "." << std::setfill('0') << std::setw(3) << ms.count() << "Z";
            return oss.str();
        }

        bool fileExists(const std::string& path) {
            return std::filesystem::exists(path) && std::filesystem::is_regular_file(path);
        }

        bool directoryExists(const std::string& path) {
            return std::filesystem::exists(path) && std::filesystem::is_directory(path);
        }

        bool createDirectory(const std::string& path) {
            try {
                return std::filesystem::create_directory(path);
            } catch (const std::exception&) {
                return false;
            }
        }

        bool createDirectories(const std::string& path) {
            try {
                return std::filesystem::create_directories(path);
            } catch (const std::exception&) {
                return false;
            }
        }

        std::string readFile(const std::string& path) {
            std::ifstream file(path);
            if (!file.is_open()) return "";
            
            std::ostringstream oss;
            oss << file.rdbuf();
            return oss.str();
        }

        bool writeFile(const std::string& path, const std::string& content) {
            std::ofstream file(path);
            if (!file.is_open()) return false;
            
            file << content;
            return file.good();
        }

        std::vector<std::string> listFiles(const std::string& directory, const std::string& extension) {
            std::vector<std::string> files;
            
            try {
                for (const auto& entry : std::filesystem::directory_iterator(directory)) {
                    if (entry.is_regular_file()) {
                        std::string filename = entry.path().filename().string();
                        if (extension.empty() || endsWith(filename, extension)) {
                            files.push_back(filename);
                        }
                    }
                }
            } catch (const std::exception&) {
                // Directory doesn't exist or can't be read
            }
            
            return files;
        }

        uint64_t getFileSize(const std::string& path) {
            try {
                return std::filesystem::file_size(path);
            } catch (const std::exception&) {
                return 0;
            }
        }

        bool deleteFile(const std::string& path) {
            try {
                return std::filesystem::remove(path);
            } catch (const std::exception&) {
                return false;
            }
        }

        std::string getFileExtension(const std::string& path) {
            size_t pos = path.find_last_of('.');
            if (pos != std::string::npos) {
                return path.substr(pos + 1);
            }
            return "";
        }

        std::string getFileName(const std::string& path) {
            return std::filesystem::path(path).filename().string();
        }

        std::string getDirectoryName(const std::string& path) {
            return std::filesystem::path(path).parent_path().string();
        }

        std::string generateRandomString(size_t length, bool alphanumeric) {
            const std::string chars = alphanumeric ? 
                "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz" :
                "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!@#$%^&*()";
            
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_int_distribution<> dis(0, chars.size() - 1);
            
            std::string result;
            result.reserve(length);
            for (size_t i = 0; i < length; ++i) {
                result += chars[dis(gen)];
            }
            return result;
        }

        std::string generateUUID() {
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_int_distribution<> dis(0, 15);
            std::uniform_int_distribution<> dis2(8, 11);
            
            std::ostringstream oss;
            oss << std::hex;
            for (int i = 0; i < 8; i++) oss << dis(gen);
            oss << "-";
            for (int i = 0; i < 4; i++) oss << dis(gen);
            oss << "-4";
            for (int i = 0; i < 3; i++) oss << dis(gen);
            oss << "-";
            oss << dis2(gen);
            for (int i = 0; i < 3; i++) oss << dis(gen);
            oss << "-";
            for (int i = 0; i < 12; i++) oss << dis(gen);
            
            return oss.str();
        }

        std::string sha256(const std::string& data) {
            unsigned char hash[SHA256_DIGEST_LENGTH];
            SHA256_CTX sha256;
            SHA256_Init(&sha256);
            SHA256_Update(&sha256, data.c_str(), data.size());
            SHA256_Final(hash, &sha256);
            
            std::ostringstream oss;
            for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
                oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
            }
            return oss.str();
        }

        bool isValidDiscordSnowflake(const std::string& snowflake) {
            if (snowflake.empty() || snowflake.length() > 20) return false;
            return std::all_of(snowflake.begin(), snowflake.end(), ::isdigit);
        }

        bool isValidEmail(const std::string& email) {
            const std::regex pattern(R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
            return std::regex_match(email, pattern);
        }

        bool isValidUrl(const std::string& url) {
            const std::regex pattern(R"(^https?://[^\s/$.?#].[^\s]*$)");
            return std::regex_match(url, pattern);
        }

        std::string getEnvironmentVariable(const std::string& name, const std::string& defaultValue) {
            const char* value = std::getenv(name.c_str());
            return value ? std::string(value) : defaultValue;
        }

        bool isValidAudioFormat(const std::string& format) {
            std::string lower = toLower(format);
            return lower == "wav" || lower == "mp3" || lower == "ogg" || 
                   lower == "flac" || lower == "m4a" || lower == "opus";
        }

        std::string getAudioMimeType(const std::string& format) {
            std::string lower = toLower(format);
            if (lower == "wav") return "audio/wav";
            if (lower == "mp3") return "audio/mpeg";
            if (lower == "ogg") return "audio/ogg";
            if (lower == "flac") return "audio/flac";
            if (lower == "m4a") return "audio/mp4";
            if (lower == "opus") return "audio/opus";
            return "application/octet-stream";
        }

        std::string escapeJsonString(const std::string& str) {
            std::ostringstream oss;
            for (char c : str) {
                switch (c) {
                    case '"': oss << "\\\""; break;
                    case '\\': oss << "\\\\"; break;
                    case '\b': oss << "\\b"; break;
                    case '\f': oss << "\\f"; break;
                    case '\n': oss << "\\n"; break;
                    case '\r': oss << "\\r"; break;
                    case '\t': oss << "\\t"; break;
                    default:
                        if (c < 0x20) {
                            oss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c);
                        } else {
                            oss << c;
                        }
                        break;
                }
            }
            return oss.str();
        }

    } // namespace utils
} // namespace dvr