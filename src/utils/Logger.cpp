#include "utils/Logger.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <chrono>
#include <filesystem>
#include <ctime>

namespace dvr {

    std::unique_ptr<Logger> Logger::instance_ = nullptr;
    std::mutex Logger::mutex_;

    void Logger::initialize(const std::string& logDirectory,
                           LogLevel level,
                           bool enableFileLogging,
                           bool enableConsoleLogging,
                           int maxLogFileSizeMB,
                           int maxLogFiles) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (!instance_) {
            instance_ = std::unique_ptr<Logger>(new Logger());
        }
        
        instance_->currentLevel_ = level;
        instance_->enableFileLogging_ = enableFileLogging;
        instance_->enableConsoleLogging_ = enableConsoleLogging;
        instance_->logDirectory_ = logDirectory;
        instance_->maxLogFileSizeMB_ = maxLogFileSizeMB;
        instance_->maxLogFiles_ = maxLogFiles;
        
        if (enableFileLogging) {
            instance_->ensureLogDirectory();
            std::string logFilePath = logDirectory + "/discord_voice_recorder.log";
            instance_->logFile_.open(logFilePath, std::ios::app);
            
            if (!instance_->logFile_.is_open()) {
                std::cerr << "Failed to open log file: " << logFilePath << std::endl;
                instance_->enableFileLogging_ = false;
            }
        }
        
        info("Logger initialized");
    }

    void Logger::shutdown() {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (instance_) {
            if (instance_->logFile_.is_open()) {
                instance_->logFile_.close();
            }
            instance_.reset();
        }
    }

    void Logger::debug(const std::string& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (instance_) {
            instance_->log(LogLevel::DEBUG, message);
        }
    }

    void Logger::info(const std::string& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (instance_) {
            instance_->log(LogLevel::INFO, message);
        }
    }

    void Logger::warning(const std::string& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (instance_) {
            instance_->log(LogLevel::WARNING, message);
        }
    }

    void Logger::error(const std::string& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (instance_) {
            instance_->log(LogLevel::ERROR, message);
        }
    }

    void Logger::critical(const std::string& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (instance_) {
            instance_->log(LogLevel::CRITICAL, message);
        }
    }

    void Logger::setLogLevel(LogLevel level) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (instance_) {
            instance_->currentLevel_ = level;
        }
    }

    LogLevel Logger::getLogLevel() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (instance_) {
            return instance_->currentLevel_;
        }
        return LogLevel::INFO;
    }

    void Logger::log(LogLevel level, const std::string& message) {
        if (!shouldLog(level)) {
            return;
        }
        
        std::string formattedMessage = formatMessage(level, message);
        
        if (enableConsoleLogging_) {
            if (level >= LogLevel::ERROR) {
                std::cerr << formattedMessage << std::endl;
            } else {
                std::cout << formattedMessage << std::endl;
            }
        }
        
        if (enableFileLogging_ && logFile_.is_open()) {
            logFile_ << formattedMessage << std::endl;
            logFile_.flush();
            
            // Check if log rotation is needed
            if (logFile_.tellp() > (maxLogFileSizeMB_ * 1024 * 1024)) {
                rotateLogFile();
            }
        }
    }

    std::string Logger::formatMessage(LogLevel level, const std::string& message) {
        std::ostringstream oss;
        oss << "[" << getCurrentTimestamp() << "] "
            << "[" << logLevelToString(level) << "] "
            << message;
        return oss.str();
    }

    std::string Logger::getCurrentTimestamp() {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;
        
        std::ostringstream oss;
        oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        oss << "." << std::setfill('0') << std::setw(3) << ms.count();
        return oss.str();
    }

    std::string Logger::logLevelToString(LogLevel level) {
        switch (level) {
            case LogLevel::DEBUG: return "DEBUG";
            case LogLevel::INFO: return "INFO";
            case LogLevel::WARNING: return "WARN";
            case LogLevel::ERROR: return "ERROR";
            case LogLevel::CRITICAL: return "CRIT";
            default: return "UNKNOWN";
        }
    }

    void Logger::rotateLogFile() {
        if (!logFile_.is_open()) {
            return;
        }
        
        logFile_.close();
        
        // Rotate existing log files
        for (int i = maxLogFiles_ - 1; i > 0; --i) {
            std::string oldFile = logDirectory_ + "/discord_voice_recorder.log." + std::to_string(i);
            std::string newFile = logDirectory_ + "/discord_voice_recorder.log." + std::to_string(i + 1);
            
            if (std::filesystem::exists(oldFile)) {
                if (i == maxLogFiles_ - 1) {
                    std::filesystem::remove(newFile); // Remove oldest log
                }
                std::filesystem::rename(oldFile, newFile);
            }
        }
        
        // Move current log to .1
        std::string currentLog = logDirectory_ + "/discord_voice_recorder.log";
        std::string rotatedLog = logDirectory_ + "/discord_voice_recorder.log.1";
        
        if (std::filesystem::exists(currentLog)) {
            std::filesystem::rename(currentLog, rotatedLog);
        }
        
        // Open new log file
        logFile_.open(currentLog, std::ios::app);
    }

    bool Logger::shouldLog(LogLevel level) const {
        return level >= currentLevel_;
    }

    void Logger::ensureLogDirectory() {
        try {
            if (!std::filesystem::exists(logDirectory_)) {
                std::filesystem::create_directories(logDirectory_);
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Failed to create log directory: " << e.what() << std::endl;
        }
    }

} // namespace dvr