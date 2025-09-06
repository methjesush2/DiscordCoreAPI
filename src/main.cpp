#include "config/ConfigManager.hpp"
#include "bot/DiscordBot.hpp"
#include "audio/AudioRecorder.hpp"
#include "audio/AudioProcessor.hpp"
#include "transcription/GroqClient.hpp"
#include "web/WebServer.hpp"
#include "web/WebSocketHandler.hpp"
#include "storage/DataStorage.hpp"
#include "utils/Logger.hpp"
#include <iostream>
#include <signal.h>
#include <memory>
#include <thread>
#include <chrono>

namespace dvr {

    class Application {
    public:
        Application() = default;
        ~Application() = default;

        bool initialize(const std::string& configPath) {
            // Load configuration
            auto& configManager = ConfigManager::getInstance();
            if (!configManager.loadConfig(configPath)) {
                std::cerr << "Failed to load configuration from: " << configPath << std::endl;
                return false;
            }

            const auto& config = configManager.getConfig();

            // Initialize logger
            LogLevel logLevel = LogLevel::INFO;
            if (config.logging.level == "DEBUG") logLevel = LogLevel::DEBUG;
            else if (config.logging.level == "WARNING") logLevel = LogLevel::WARNING;
            else if (config.logging.level == "ERROR") logLevel = LogLevel::ERROR;
            else if (config.logging.level == "CRITICAL") logLevel = LogLevel::CRITICAL;

            Logger::initialize(
                config.logging.directory,
                logLevel,
                config.logging.enableFileLogging,
                config.logging.enableConsoleLogging,
                config.logging.maxLogFileSizeMB,
                config.logging.maxLogFiles
            );

            Logger::info("Starting Discord Voice Recorder application");

            // Initialize components
            if (!initializeComponents(config)) {
                Logger::error("Failed to initialize application components");
                return false;
            }

            Logger::info("Application initialized successfully");
            return true;
        }

        void run() {
            Logger::info("Starting application services");

            // Start web server
            webServer_->start();
            Logger::info("Web server started on " + 
                        ConfigManager::getInstance().getWebConfig().host + ":" + 
                        std::to_string(ConfigManager::getInstance().getWebConfig().port));

            // Start Discord bot
            std::thread botThread([this]() {
                discordBot_->run();
            });

            Logger::info("Discord bot started");
            Logger::info("Application is running. Press Ctrl+C to stop.");

            // Wait for shutdown signal
            while (isRunning_) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }

            // Cleanup
            Logger::info("Shutting down application");
            
            discordBot_->shutdown();
            if (botThread.joinable()) {
                botThread.join();
            }

            webServer_->stop();
            audioProcessor_->shutdown();
            groqClient_->shutdown();
            dataStorage_->shutdown();

            Logger::info("Application shutdown complete");
            Logger::shutdown();
        }

        void stop() {
            isRunning_ = false;
        }

    private:
        std::unique_ptr<DiscordBot> discordBot_;
        std::unique_ptr<AudioRecorder> audioRecorder_;
        std::unique_ptr<AudioProcessor> audioProcessor_;
        std::unique_ptr<GroqClient> groqClient_;
        std::unique_ptr<WebServer> webServer_;
        std::shared_ptr<WebSocketHandler> webSocketHandler_;
        std::unique_ptr<DataStorage> dataStorage_;
        
        std::atomic<bool> isRunning_{true};

        bool initializeComponents(const AppConfig& config) {
            try {
                // Initialize data storage
                dataStorage_ = std::make_unique<DataStorage>();
                if (!dataStorage_->initialize("data")) {
                    Logger::error("Failed to initialize data storage");
                    return false;
                }

                // Initialize Groq client
                groqClient_ = std::make_unique<GroqClient>();
                if (!groqClient_->initialize(config.groq)) {
                    Logger::error("Failed to initialize Groq client");
                    return false;
                }

                // Initialize WebSocket handler
                webSocketHandler_ = std::make_shared<WebSocketHandler>();
                if (!webSocketHandler_->initialize()) {
                    Logger::error("Failed to initialize WebSocket handler");
                    return false;
                }

                // Initialize audio processor
                audioProcessor_ = std::make_unique<AudioProcessor>();
                audioProcessor_->setGroqClient(groqClient_);
                audioProcessor_->setDataStorage(dataStorage_);
                audioProcessor_->setWebSocketHandler(webSocketHandler_);
                if (!audioProcessor_->initialize(config.audio)) {
                    Logger::error("Failed to initialize audio processor");
                    return false;
                }

                // Initialize audio recorder
                audioRecorder_ = std::make_unique<AudioRecorder>();
                audioRecorder_->setAudioProcessor(audioProcessor_);
                audioRecorder_->setWebSocketHandler(webSocketHandler_);
                if (!audioRecorder_->initialize(config.audio)) {
                    Logger::error("Failed to initialize audio recorder");
                    return false;
                }

                // Initialize Discord bot
                discordBot_ = std::make_unique<DiscordBot>();
                discordBot_->setWebSocketHandler(webSocketHandler_);
                if (!discordBot_->initialize(config.discord)) {
                    Logger::error("Failed to initialize Discord bot");
                    return false;
                }

                // Initialize web server
                webServer_ = std::make_unique<WebServer>();
                webServer_->setWebSocketHandler(webSocketHandler_);
                
                // Set up authentication handler
                webServer_->setAuthHandler([&config](const HttpRequest& request) -> bool {
                    if (!config.web.enableAuth) {
                        return true;
                    }
                    
                    // Simple token-based authentication
                    auto authHeader = request.headers.find("Authorization");
                    if (authHeader == request.headers.end()) {
                        return false;
                    }
                    
                    std::string expectedAuth = "Bearer " + config.web.authSecret;
                    return authHeader->second == expectedAuth;
                });

                if (!webServer_->initialize(config.web)) {
                    Logger::error("Failed to initialize web server");
                    return false;
                }

                setupWebRoutes();

                return true;
            }
            catch (const std::exception& e) {
                Logger::error("Exception during component initialization: " + std::string(e.what()));
                return false;
            }
        }

        void setupWebRoutes() {
            // API routes
            webServer_->addRoute("GET", "/api/health", [](const HttpRequest&) -> HttpResponse {
                HttpResponse response;
                response.contentType = "application/json";
                response.body = R"({"status": "healthy", "timestamp": ")" + 
                               std::to_string(std::chrono::duration_cast<std::chrono::seconds>(
                                   std::chrono::system_clock::now().time_since_epoch()).count()) + "\"}";
                return response;
            });

            webServer_->addRoute("GET", "/api/sessions", [this](const HttpRequest&) -> HttpResponse {
                HttpResponse response;
                response.contentType = "application/json";
                
                auto sessions = discordBot_->getActiveSessions();
                // TODO: Serialize sessions to JSON
                response.body = "[]"; // Placeholder
                
                return response;
            });

            webServer_->addRoute("GET", "/api/transcriptions", [this](const HttpRequest& request) -> HttpResponse {
                HttpResponse response;
                response.contentType = "application/json";
                
                // TODO: Parse query parameters and return transcriptions
                response.body = "[]"; // Placeholder
                
                return response;
            });

            // Static file serving
            webServer_->addStaticRoute("/", ConfigManager::getInstance().getWebConfig().staticDirectory);
        }
    };

} // namespace dvr

// Global application instance for signal handling
std::unique_ptr<dvr::Application> g_application;

void signalHandler(int signal) {
    if (g_application) {
        dvr::Logger::info("Received signal " + std::to_string(signal) + ", shutting down gracefully");
        g_application->stop();
    }
}

int main(int argc, char* argv[]) {
    // Set up signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    std::string configPath = "config/config.json";
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--config" || arg == "-c") {
            if (i + 1 < argc) {
                configPath = argv[++i];
            } else {
                std::cerr << "Error: --config requires a file path" << std::endl;
                return 1;
            }
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Discord Voice Recorder\n"
                      << "Usage: " << argv[0] << " [options]\n"
                      << "Options:\n"
                      << "  -c, --config <path>  Configuration file path (default: config/config.json)\n"
                      << "  -h, --help           Show this help message\n";
            return 0;
        } else {
            std::cerr << "Error: Unknown argument: " << arg << std::endl;
            return 1;
        }
    }

    try {
        // Create and initialize application
        g_application = std::make_unique<dvr::Application>();
        
        if (!g_application->initialize(configPath)) {
            std::cerr << "Failed to initialize application" << std::endl;
            return 1;
        }

        // Run application
        g_application->run();
        
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        dvr::Logger::critical("Fatal error: " + std::string(e.what()));
        return 1;
    }
    catch (...) {
        std::cerr << "Unknown fatal error occurred" << std::endl;
        dvr::Logger::critical("Unknown fatal error occurred");
        return 1;
    }
}