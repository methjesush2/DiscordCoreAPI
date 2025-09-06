#pragma once

#include "common/Types.hpp"
#include <discordcoreapi/Index.hpp>
#include <memory>
#include <thread>
#include <atomic>
#include <queue>
#include <mutex>
#include <condition_variable>

namespace dvr {

    class AudioProcessor;
    class WebSocketHandler;

    class AudioRecorder {
    public:
        AudioRecorder();
        ~AudioRecorder();

        bool initialize(const AudioConfig& config);
        void shutdown();

        // Recording control
        bool startRecording(snowflake guildId, snowflake channelId, 
                           discord_core_api::voice_connection* voiceConnection);
        bool stopRecording(snowflake guildId);
        bool isRecording(snowflake guildId) const;

        // Audio data handling
        void processVoiceData(snowflake guildId, const discord_core_api::voice_user_payload& voiceData);
        
        // Configuration
        void setAudioProcessor(std::shared_ptr<AudioProcessor> processor);
        void setWebSocketHandler(std::shared_ptr<WebSocketHandler> handler);

    private:
        struct RecordingContext {
            snowflake guildId;
            snowflake channelId;
            discord_core_api::voice_connection* voiceConnection;
            std::atomic<bool> isActive{false};
            system_clock::time_point startTime;
            std::string sessionId;
            std::unordered_map<uint64_t, std::unique_ptr<UserAudioBuffer>> userBuffers;
            std::mutex bufferMutex;
        };

        struct UserAudioBuffer {
            snowflake userId;
            std::queue<AudioData> audioQueue;
            std::mutex queueMutex;
            system_clock::time_point lastActivity;
            std::string currentFilePath;
            std::ofstream audioFile;
            size_t totalSamples = 0;
            bool isWriting = false;
        };

        AudioConfig config_;
        std::shared_ptr<AudioProcessor> audioProcessor_;
        std::shared_ptr<WebSocketHandler> webSocketHandler_;
        
        std::unordered_map<uint64_t, std::unique_ptr<RecordingContext>> recordingContexts_;
        mutable std::mutex contextsMutex_;
        
        std::thread processingThread_;
        std::atomic<bool> shouldStop_{false};
        std::queue<AudioData> processingQueue_;
        std::mutex queueMutex_;
        std::condition_variable queueCondition_;
        
        // Audio processing
        void processingLoop();
        void processAudioData(const AudioData& audioData);
        
        // File management
        std::string generateAudioFilePath(snowflake userId, snowflake channelId, 
                                        const system_clock::time_point& timestamp);
        bool createAudioFile(UserAudioBuffer& buffer, snowflake channelId);
        void closeAudioFile(UserAudioBuffer& buffer);
        
        // Audio format conversion
        std::vector<uint8_t> convertPCMToWAV(const std::vector<uint8_t>& pcmData, 
                                           uint32_t sampleRate, uint16_t channels, uint16_t bitDepth);
        void writeWAVHeader(std::ofstream& file, uint32_t sampleRate, 
                           uint16_t channels, uint16_t bitDepth, uint32_t dataSize);
        
        // Buffer management
        UserAudioBuffer* getUserBuffer(RecordingContext& context, snowflake userId);
        void cleanupInactiveBuffers(RecordingContext& context);
        void flushUserBuffer(UserAudioBuffer& buffer, snowflake channelId);
        
        // Voice activity detection
        bool detectVoiceActivity(const std::vector<uint8_t>& audioData);
        float calculateRMS(const std::vector<uint8_t>& audioData);
        
        // Utility functions
        std::string formatTimestamp(const system_clock::time_point& timestamp);
        void ensureDirectoryExists(const std::string& path);
    };

} // namespace dvr