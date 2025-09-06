#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <cstdint>
#include <discordcoreapi/Index.hpp>

namespace dvr {

    using namespace discord_core_api;
    using namespace std::chrono;

    // Audio data structures
    struct AudioData {
        std::vector<uint8_t> rawData;
        snowflake userId;
        snowflake channelId;
        system_clock::time_point timestamp;
        uint32_t sampleRate;
        uint16_t channels;
        std::string format;
    };

    struct TranscriptionData {
        std::string text;
        snowflake userId;
        snowflake channelId;
        system_clock::time_point timestamp;
        std::string audioFilePath;
        float confidence;
        std::string language;
    };

    // Configuration structures
    struct DiscordConfig {
        std::string botToken;
        std::string applicationId;
        std::vector<snowflake> allowedGuilds;
        std::vector<snowflake> allowedChannels;
        bool autoJoinVoiceChannels = false;
    };

    struct GroqConfig {
        std::string apiKey;
        std::string baseUrl = "https://api.groq.com/openai/v1";
        std::string model = "whisper-large-v3-turbo";
        int maxRetries = 3;
        int timeoutSeconds = 30;
    };

    struct AudioConfig {
        bool deleteAfterTranscription = true;
        std::string audioFormat = "wav";
        uint32_t sampleRate = 48000;
        uint16_t channels = 1;
        uint16_t bitDepth = 16;
        std::string storageDirectory = "data/audio";
        int maxRecordingDurationMinutes = 60;
    };

    struct WebConfig {
        std::string host = "0.0.0.0";
        uint16_t port = 12000;
        std::string staticDirectory = "web/static";
        std::string templatesDirectory = "web/templates";
        bool enableAuth = true;
        std::string authSecret;
        std::vector<std::string> allowedOrigins;
    };

    struct LoggingConfig {
        std::string level = "INFO";
        std::string directory = "logs";
        bool enableFileLogging = true;
        bool enableConsoleLogging = true;
        int maxLogFileSizeMB = 100;
        int maxLogFiles = 10;
    };

    struct AppConfig {
        DiscordConfig discord;
        GroqConfig groq;
        AudioConfig audio;
        WebConfig web;
        LoggingConfig logging;
    };

    // Voice recording states
    enum class RecordingState {
        STOPPED,
        STARTING,
        RECORDING,
        STOPPING,
        ERROR
    };

    // Web socket message types
    enum class WebSocketMessageType {
        TRANSCRIPTION_UPDATE,
        USER_JOINED,
        USER_LEFT,
        RECORDING_STATE_CHANGED,
        ERROR_MESSAGE
    };

    struct WebSocketMessage {
        WebSocketMessageType type;
        std::string data;
        system_clock::time_point timestamp;
    };

    // Voice user information
    struct VoiceUserInfo {
        snowflake userId;
        std::string username;
        std::string displayName;
        std::string avatarUrl;
        bool isSpeaking = false;
        system_clock::time_point lastActivity;
        RecordingState recordingState = RecordingState::STOPPED;
    };

    // Channel recording session
    struct RecordingSession {
        snowflake channelId;
        std::string channelName;
        snowflake guildId;
        std::string guildName;
        system_clock::time_point startTime;
        std::vector<VoiceUserInfo> activeUsers;
        RecordingState state = RecordingState::STOPPED;
        std::string sessionId;
    };

} // namespace dvr