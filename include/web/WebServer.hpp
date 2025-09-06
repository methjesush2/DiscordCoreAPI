#pragma once

#include "common/Types.hpp"
#include "web/WebSocketHandler.hpp"
#include <memory>
#include <thread>
#include <atomic>
#include <string>
#include <unordered_map>
#include <functional>

namespace dvr {

    class WebSocketHandler;

    struct HttpRequest {
        std::string method;
        std::string path;
        std::string query;
        std::unordered_map<std::string, std::string> headers;
        std::string body;
        std::string clientIp;
    };

    struct HttpResponse {
        int statusCode = 200;
        std::unordered_map<std::string, std::string> headers;
        std::string body;
        std::string contentType = "text/html";
    };

    using HttpHandler = std::function<HttpResponse(const HttpRequest&)>;

    class WebServer {
    public:
        WebServer();
        ~WebServer();

        bool initialize(const WebConfig& config);
        void start();
        void stop();
        bool isRunning() const;

        // Route management
        void addRoute(const std::string& method, const std::string& path, HttpHandler handler);
        void addStaticRoute(const std::string& path, const std::string& directory);
        
        // WebSocket support
        void setWebSocketHandler(std::shared_ptr<WebSocketHandler> handler);
        
        // Authentication
        void setAuthHandler(std::function<bool(const HttpRequest&)> authHandler);

    private:
        WebConfig config_;
        std::shared_ptr<WebSocketHandler> webSocketHandler_;
        std::function<bool(const HttpRequest&)> authHandler_;
        
        std::unordered_map<std::string, std::unordered_map<std::string, HttpHandler>> routes_;
        std::unordered_map<std::string, std::string> staticRoutes_;
        
        std::thread serverThread_;
        std::atomic<bool> isRunning_{false};
        std::atomic<bool> shouldStop_{false};
        
        int serverSocket_ = -1;
        
        // Server implementation
        void serverLoop();
        void handleClient(int clientSocket);
        
        // HTTP parsing
        HttpRequest parseHttpRequest(const std::string& requestData);
        std::string buildHttpResponse(const HttpResponse& response);
        
        // Route handling
        HttpResponse handleRequest(const HttpRequest& request);
        HttpResponse handleStaticFile(const std::string& filePath);
        HttpResponse handle404();
        HttpResponse handle500(const std::string& error);
        
        // WebSocket upgrade
        bool isWebSocketUpgrade(const HttpRequest& request);
        void handleWebSocketUpgrade(int clientSocket, const HttpRequest& request);
        std::string generateWebSocketAccept(const std::string& key);
        
        // Authentication
        bool authenticateRequest(const HttpRequest& request);
        HttpResponse handleAuthFailure();
        
        // Utility functions
        std::string getMimeType(const std::string& filePath);
        std::string readFile(const std::string& filePath);
        bool fileExists(const std::string& filePath);
        std::string urlDecode(const std::string& encoded);
        std::unordered_map<std::string, std::string> parseQueryString(const std::string& query);
        
        // Default route handlers
        HttpResponse handleIndex(const HttpRequest& request);
        HttpResponse handleApi(const HttpRequest& request);
        HttpResponse handleHealth(const HttpRequest& request);
        
        // Socket utilities
        bool createServerSocket();
        void closeServerSocket();
        std::string getClientIP(int clientSocket);
        
        // CORS handling
        void addCorsHeaders(HttpResponse& response);
        bool isOriginAllowed(const std::string& origin);
    };

} // namespace dvr