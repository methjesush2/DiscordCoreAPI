#pragma once

#include "common/Types.hpp"
#include <memory>
#include <thread>
#include <atomic>
#include <vector>
#include <mutex>
#include <unordered_map>
#include <functional>

namespace dvr {

    struct WebSocketClient {
        int socket;
        std::string id;
        std::string userAgent;
        std::string origin;
        system_clock::time_point connectedAt;
        system_clock::time_point lastPing;
        bool isAuthenticated = false;
        std::unordered_map<std::string, std::string> metadata;
    };

    using MessageHandler = std::function<void(const std::string& clientId, const std::string& message)>;

    class WebSocketHandler {
    public:
        WebSocketHandler();
        ~WebSocketHandler();

        bool initialize();
        void shutdown();

        // Client management
        void addClient(int socket, const std::string& userAgent, const std::string& origin);
        void removeClient(const std::string& clientId);
        void removeClient(int socket);
        bool hasClient(const std::string& clientId) const;
        std::vector<std::string> getClientIds() const;
        size_t getClientCount() const;

        // Message handling
        void setMessageHandler(MessageHandler handler);
        void broadcastMessage(const WebSocketMessage& message);
        void sendMessage(const std::string& clientId, const WebSocketMessage& message);
        void sendMessage(const std::string& clientId, const std::string& message);

        // Transcription updates
        void broadcastTranscription(const TranscriptionData& transcription);
        void broadcastUserJoined(const VoiceUserInfo& user, snowflake channelId);
        void broadcastUserLeft(snowflake userId, snowflake channelId);
        void broadcastRecordingStateChanged(const RecordingSession& session);
        void broadcastError(const std::string& error);

        // Authentication
        void authenticateClient(const std::string& clientId);
        bool isClientAuthenticated(const std::string& clientId) const;

    private:
        std::unordered_map<std::string, std::unique_ptr<WebSocketClient>> clients_;
        std::unordered_map<int, std::string> socketToClientId_;
        mutable std::mutex clientsMutex_;
        
        MessageHandler messageHandler_;
        
        std::thread pingThread_;
        std::atomic<bool> shouldStop_{false};
        
        // Message processing
        void handleClientMessage(const std::string& clientId, const std::string& message);
        void processIncomingMessage(const std::string& clientId, const std::string& rawMessage);
        
        // WebSocket protocol
        std::string encodeWebSocketFrame(const std::string& message, uint8_t opcode = 0x1);
        std::string decodeWebSocketFrame(const std::string& frame, bool& isComplete);
        bool sendRawMessage(int socket, const std::string& message);
        
        // Connection management
        void pingLoop();
        void pingClient(const std::string& clientId);
        void handlePong(const std::string& clientId);
        void closeClient(const std::string& clientId, uint16_t code = 1000, const std::string& reason = "");
        
        // Message serialization
        std::string serializeMessage(const WebSocketMessage& message);
        std::string serializeTranscription(const TranscriptionData& transcription);
        std::string serializeUserInfo(const VoiceUserInfo& user);
        std::string serializeSession(const RecordingSession& session);
        
        // Utility functions
        std::string generateClientId();
        system_clock::time_point getCurrentTime();
        bool isValidWebSocketFrame(const std::string& frame);
        
        // Client validation
        bool validateClient(const WebSocketClient& client) const;
        void cleanupInactiveClients();
    };

} // namespace dvr