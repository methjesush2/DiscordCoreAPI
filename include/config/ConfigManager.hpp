#pragma once

#include "common/Types.hpp"
#include <string>
#include <memory>

namespace dvr {

    class ConfigManager {
    public:
        static ConfigManager& getInstance();
        
        bool loadConfig(const std::string& configPath);
        bool saveConfig(const std::string& configPath) const;
        
        const AppConfig& getConfig() const { return config_; }
        AppConfig& getConfig() { return config_; }
        
        // Convenience getters
        const DiscordConfig& getDiscordConfig() const { return config_.discord; }
        const GroqConfig& getGroqConfig() const { return config_.groq; }
        const AudioConfig& getAudioConfig() const { return config_.audio; }
        const WebConfig& getWebConfig() const { return config_.web; }
        const LoggingConfig& getLoggingConfig() const { return config_.logging; }
        
        // Validation
        bool validateConfig() const;
        std::vector<std::string> getConfigErrors() const;
        
    private:
        ConfigManager() = default;
        ~ConfigManager() = default;
        ConfigManager(const ConfigManager&) = delete;
        ConfigManager& operator=(const ConfigManager&) = delete;
        
        AppConfig config_;
        mutable std::vector<std::string> configErrors_;
        
        void setDefaults();
        bool parseJsonConfig(const std::string& jsonContent);
        std::string generateJsonConfig() const;
    };

} // namespace dvr