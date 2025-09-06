#include "config/ConfigManager.hpp"
#include "utils/Logger.hpp"
#include <fstream>
#include <sstream>
#include <regex>
#include <jsonifier/Index.hpp>

namespace dvr {

    ConfigManager& ConfigManager::getInstance() {
        static ConfigManager instance;
        return instance;
    }

    bool ConfigManager::loadConfig(const std::string& configPath) {
        try {
            std::ifstream file(configPath);
            if (!file.is_open()) {
                Logger::error("Failed to open config file: " + configPath);
                setDefaults();
                return false;
            }

            std::stringstream buffer;
            buffer << file.rdbuf();
            std::string jsonContent = buffer.str();
            file.close();

            if (!parseJsonConfig(jsonContent)) {
                Logger::error("Failed to parse config file: " + configPath);
                setDefaults();
                return false;
            }

            if (!validateConfig()) {
                Logger::error("Config validation failed");
                for (const auto& error : getConfigErrors()) {
                    Logger::error("Config error: " + error);
                }
                return false;
            }

            Logger::info("Configuration loaded successfully from: " + configPath);
            return true;
        }
        catch (const std::exception& e) {
            Logger::error("Exception loading config: " + std::string(e.what()));
            setDefaults();
            return false;
        }
    }

    bool ConfigManager::saveConfig(const std::string& configPath) const {
        try {
            std::ofstream file(configPath);
            if (!file.is_open()) {
                Logger::error("Failed to create config file: " + configPath);
                return false;
            }

            std::string jsonContent = generateJsonConfig();
            file << jsonContent;
            file.close();

            Logger::info("Configuration saved to: " + configPath);
            return true;
        }
        catch (const std::exception& e) {
            Logger::error("Exception saving config: " + std::string(e.what()));
            return false;
        }
    }

    bool ConfigManager::validateConfig() const {
        configErrors_.clear();

        // Validate Discord config
        if (config_.discord.botToken.empty()) {
            configErrors_.push_back("Discord bot token is required");
        }
        if (config_.discord.applicationId.empty()) {
            configErrors_.push_back("Discord application ID is required");
        }

        // Validate Groq config
        if (config_.groq.apiKey.empty()) {
            configErrors_.push_back("Groq API key is required");
        }
        if (config_.groq.baseUrl.empty()) {
            configErrors_.push_back("Groq base URL is required");
        }

        // Validate web config
        if (config_.web.port == 0) {
            configErrors_.push_back("Web server port must be specified");
        }
        if (config_.web.enableAuth && config_.web.authSecret.empty()) {
            configErrors_.push_back("Auth secret is required when authentication is enabled");
        }

        // Validate audio config
        if (config_.audio.storageDirectory.empty()) {
            configErrors_.push_back("Audio storage directory is required");
        }
        if (config_.audio.sampleRate == 0) {
            configErrors_.push_back("Audio sample rate must be specified");
        }

        return configErrors_.empty();
    }

    std::vector<std::string> ConfigManager::getConfigErrors() const {
        return configErrors_;
    }

    void ConfigManager::setDefaults() {
        config_ = AppConfig{};
        
        // Discord defaults
        config_.discord.autoJoinVoiceChannels = false;
        
        // Groq defaults
        config_.groq.baseUrl = "https://api.groq.com/openai/v1";
        config_.groq.model = "whisper-large-v3-turbo";
        config_.groq.maxRetries = 3;
        config_.groq.timeoutSeconds = 30;
        
        // Audio defaults
        config_.audio.deleteAfterTranscription = true;
        config_.audio.audioFormat = "wav";
        config_.audio.sampleRate = 48000;
        config_.audio.channels = 1;
        config_.audio.bitDepth = 16;
        config_.audio.storageDirectory = "data/audio";
        config_.audio.maxRecordingDurationMinutes = 60;
        
        // Web defaults
        config_.web.host = "0.0.0.0";
        config_.web.port = 12000;
        config_.web.staticDirectory = "web/static";
        config_.web.templatesDirectory = "web/templates";
        config_.web.enableAuth = true;
        config_.web.allowedOrigins = {"*"};
        
        // Logging defaults
        config_.logging.level = "INFO";
        config_.logging.directory = "logs";
        config_.logging.enableFileLogging = true;
        config_.logging.enableConsoleLogging = true;
        config_.logging.maxLogFileSizeMB = 100;
        config_.logging.maxLogFiles = 10;
    }

    bool ConfigManager::parseJsonConfig(const std::string& jsonContent) {
        try {
            jsonifier::jsonifier_core parser;
            jsonifier::value jsonValue;
            
            auto result = parser.parseJson(jsonValue, jsonContent);
            if (result != jsonifier::parse_errors::Success) {
                Logger::error("JSON parsing failed");
                return false;
            }

            // Parse Discord config
            if (jsonValue.contains("discord")) {
                auto& discord = jsonValue["discord"];
                if (discord.contains("botToken")) {
                    config_.discord.botToken = discord["botToken"].getString();
                }
                if (discord.contains("applicationId")) {
                    config_.discord.applicationId = discord["applicationId"].getString();
                }
                if (discord.contains("autoJoinVoiceChannels")) {
                    config_.discord.autoJoinVoiceChannels = discord["autoJoinVoiceChannels"].getBool();
                }
                if (discord.contains("allowedGuilds")) {
                    auto& guilds = discord["allowedGuilds"];
                    for (size_t i = 0; i < guilds.getArraySize(); ++i) {
                        config_.discord.allowedGuilds.push_back(
                            snowflake{guilds[i].getString()}
                        );
                    }
                }
                if (discord.contains("allowedChannels")) {
                    auto& channels = discord["allowedChannels"];
                    for (size_t i = 0; i < channels.getArraySize(); ++i) {
                        config_.discord.allowedChannels.push_back(
                            snowflake{channels[i].getString()}
                        );
                    }
                }
            }

            // Parse Groq config
            if (jsonValue.contains("groq")) {
                auto& groq = jsonValue["groq"];
                if (groq.contains("apiKey")) {
                    config_.groq.apiKey = groq["apiKey"].getString();
                }
                if (groq.contains("baseUrl")) {
                    config_.groq.baseUrl = groq["baseUrl"].getString();
                }
                if (groq.contains("model")) {
                    config_.groq.model = groq["model"].getString();
                }
                if (groq.contains("maxRetries")) {
                    config_.groq.maxRetries = groq["maxRetries"].getInt64();
                }
                if (groq.contains("timeoutSeconds")) {
                    config_.groq.timeoutSeconds = groq["timeoutSeconds"].getInt64();
                }
            }

            // Parse Audio config
            if (jsonValue.contains("audio")) {
                auto& audio = jsonValue["audio"];
                if (audio.contains("deleteAfterTranscription")) {
                    config_.audio.deleteAfterTranscription = audio["deleteAfterTranscription"].getBool();
                }
                if (audio.contains("audioFormat")) {
                    config_.audio.audioFormat = audio["audioFormat"].getString();
                }
                if (audio.contains("sampleRate")) {
                    config_.audio.sampleRate = audio["sampleRate"].getUint64();
                }
                if (audio.contains("channels")) {
                    config_.audio.channels = audio["channels"].getUint64();
                }
                if (audio.contains("bitDepth")) {
                    config_.audio.bitDepth = audio["bitDepth"].getUint64();
                }
                if (audio.contains("storageDirectory")) {
                    config_.audio.storageDirectory = audio["storageDirectory"].getString();
                }
                if (audio.contains("maxRecordingDurationMinutes")) {
                    config_.audio.maxRecordingDurationMinutes = audio["maxRecordingDurationMinutes"].getInt64();
                }
            }

            // Parse Web config
            if (jsonValue.contains("web")) {
                auto& web = jsonValue["web"];
                if (web.contains("host")) {
                    config_.web.host = web["host"].getString();
                }
                if (web.contains("port")) {
                    config_.web.port = web["port"].getUint64();
                }
                if (web.contains("staticDirectory")) {
                    config_.web.staticDirectory = web["staticDirectory"].getString();
                }
                if (web.contains("templatesDirectory")) {
                    config_.web.templatesDirectory = web["templatesDirectory"].getString();
                }
                if (web.contains("enableAuth")) {
                    config_.web.enableAuth = web["enableAuth"].getBool();
                }
                if (web.contains("authSecret")) {
                    config_.web.authSecret = web["authSecret"].getString();
                }
                if (web.contains("allowedOrigins")) {
                    auto& origins = web["allowedOrigins"];
                    config_.web.allowedOrigins.clear();
                    for (size_t i = 0; i < origins.getArraySize(); ++i) {
                        config_.web.allowedOrigins.push_back(origins[i].getString());
                    }
                }
            }

            // Parse Logging config
            if (jsonValue.contains("logging")) {
                auto& logging = jsonValue["logging"];
                if (logging.contains("level")) {
                    config_.logging.level = logging["level"].getString();
                }
                if (logging.contains("directory")) {
                    config_.logging.directory = logging["directory"].getString();
                }
                if (logging.contains("enableFileLogging")) {
                    config_.logging.enableFileLogging = logging["enableFileLogging"].getBool();
                }
                if (logging.contains("enableConsoleLogging")) {
                    config_.logging.enableConsoleLogging = logging["enableConsoleLogging"].getBool();
                }
                if (logging.contains("maxLogFileSizeMB")) {
                    config_.logging.maxLogFileSizeMB = logging["maxLogFileSizeMB"].getInt64();
                }
                if (logging.contains("maxLogFiles")) {
                    config_.logging.maxLogFiles = logging["maxLogFiles"].getInt64();
                }
            }

            return true;
        }
        catch (const std::exception& e) {
            Logger::error("Exception parsing JSON config: " + std::string(e.what()));
            return false;
        }
    }

    std::string ConfigManager::generateJsonConfig() const {
        jsonifier::jsonifier_core serializer;
        jsonifier::value jsonValue;

        // Discord config
        jsonValue["discord"]["botToken"] = config_.discord.botToken;
        jsonValue["discord"]["applicationId"] = config_.discord.applicationId;
        jsonValue["discord"]["autoJoinVoiceChannels"] = config_.discord.autoJoinVoiceChannels;
        
        jsonifier::value guildsArray;
        for (size_t i = 0; i < config_.discord.allowedGuilds.size(); ++i) {
            guildsArray[i] = std::to_string(config_.discord.allowedGuilds[i]);
        }
        jsonValue["discord"]["allowedGuilds"] = guildsArray;
        
        jsonifier::value channelsArray;
        for (size_t i = 0; i < config_.discord.allowedChannels.size(); ++i) {
            channelsArray[i] = std::to_string(config_.discord.allowedChannels[i]);
        }
        jsonValue["discord"]["allowedChannels"] = channelsArray;

        // Groq config
        jsonValue["groq"]["apiKey"] = config_.groq.apiKey;
        jsonValue["groq"]["baseUrl"] = config_.groq.baseUrl;
        jsonValue["groq"]["model"] = config_.groq.model;
        jsonValue["groq"]["maxRetries"] = config_.groq.maxRetries;
        jsonValue["groq"]["timeoutSeconds"] = config_.groq.timeoutSeconds;

        // Audio config
        jsonValue["audio"]["deleteAfterTranscription"] = config_.audio.deleteAfterTranscription;
        jsonValue["audio"]["audioFormat"] = config_.audio.audioFormat;
        jsonValue["audio"]["sampleRate"] = config_.audio.sampleRate;
        jsonValue["audio"]["channels"] = config_.audio.channels;
        jsonValue["audio"]["bitDepth"] = config_.audio.bitDepth;
        jsonValue["audio"]["storageDirectory"] = config_.audio.storageDirectory;
        jsonValue["audio"]["maxRecordingDurationMinutes"] = config_.audio.maxRecordingDurationMinutes;

        // Web config
        jsonValue["web"]["host"] = config_.web.host;
        jsonValue["web"]["port"] = config_.web.port;
        jsonValue["web"]["staticDirectory"] = config_.web.staticDirectory;
        jsonValue["web"]["templatesDirectory"] = config_.web.templatesDirectory;
        jsonValue["web"]["enableAuth"] = config_.web.enableAuth;
        jsonValue["web"]["authSecret"] = config_.web.authSecret;
        
        jsonifier::value originsArray;
        for (size_t i = 0; i < config_.web.allowedOrigins.size(); ++i) {
            originsArray[i] = config_.web.allowedOrigins[i];
        }
        jsonValue["web"]["allowedOrigins"] = originsArray;

        // Logging config
        jsonValue["logging"]["level"] = config_.logging.level;
        jsonValue["logging"]["directory"] = config_.logging.directory;
        jsonValue["logging"]["enableFileLogging"] = config_.logging.enableFileLogging;
        jsonValue["logging"]["enableConsoleLogging"] = config_.logging.enableConsoleLogging;
        jsonValue["logging"]["maxLogFileSizeMB"] = config_.logging.maxLogFileSizeMB;
        jsonValue["logging"]["maxLogFiles"] = config_.logging.maxLogFiles;

        return serializer.serializeJson(jsonValue);
    }

} // namespace dvr