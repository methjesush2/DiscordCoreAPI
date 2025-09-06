#pragma once

#include <string>
#include <memory>
#include <mutex>
#include <fstream>

namespace dvr {

    enum class LogLevel {
        DEBUG = 0,
        INFO = 1,
        WARNING = 2,
        ERROR = 3,
        CRITICAL = 4
    };

    class Logger {
    public:
        static void initialize(const std::string& logDirectory = "logs",
                             LogLevel level = LogLevel::INFO,
                             bool enableFileLogging = true,
                             bool enableConsoleLogging = true,
                             int maxLogFileSizeMB = 100,
                             int maxLogFiles = 10);
        
        static void shutdown();
        
        static void debug(const std::string& message);
        static void info(const std::string& message);
        static void warning(const std::string& message);
        static void error(const std::string& message);
        static void critical(const std::string& message);
        
        static void setLogLevel(LogLevel level);
        static LogLevel getLogLevel();
        
    private:
        Logger() = default;
        ~Logger() = default;
        
        static std::unique_ptr<Logger> instance_;
        static std::mutex mutex_;
        
        LogLevel currentLevel_ = LogLevel::INFO;
        bool enableFileLogging_ = true;
        bool enableConsoleLogging_ = true;
        std::string logDirectory_;
        std::ofstream logFile_;
        int maxLogFileSizeMB_ = 100;
        int maxLogFiles_ = 10;
        
        void log(LogLevel level, const std::string& message);
        std::string formatMessage(LogLevel level, const std::string& message);
        std::string getCurrentTimestamp();
        std::string logLevelToString(LogLevel level);
        void rotateLogFile();
        bool shouldLog(LogLevel level) const;
        void ensureLogDirectory();
    };

} // namespace dvr