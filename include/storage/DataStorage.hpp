#pragma once

#include "common/Types.hpp"
#include <vector>
#include <memory>
#include <mutex>

namespace dvr {

    class DataStorage {
    public:
        DataStorage();
        ~DataStorage();

        bool initialize(const std::string& dataDirectory = "data");
        void shutdown();

        // Transcription storage
        bool storeTranscription(const TranscriptionData& transcription);
        std::vector<TranscriptionData> getTranscriptions(snowflake channelId, 
                                                        const system_clock::time_point& startTime,
                                                        const system_clock::time_point& endTime);
        std::vector<TranscriptionData> getTranscriptionsByUser(snowflake userId,
                                                              const system_clock::time_point& startTime,
                                                              const system_clock::time_point& endTime);
        bool deleteTranscription(const std::string& transcriptionId);

        // Session storage
        bool storeSession(const RecordingSession& session);
        std::vector<RecordingSession> getSessions(snowflake guildId);
        RecordingSession* getSession(const std::string& sessionId);
        bool updateSession(const RecordingSession& session);
        bool deleteSession(const std::string& sessionId);

        // Audio file management
        bool linkAudioToTranscription(const std::string& transcriptionId, const std::string& audioFilePath);
        std::string getAudioFilePath(const std::string& transcriptionId);
        bool deleteAudioFile(const std::string& audioFilePath);
        std::vector<std::string> getOrphanedAudioFiles();

        // Search and filtering
        std::vector<TranscriptionData> searchTranscriptions(const std::string& query,
                                                           snowflake channelId = snowflake{},
                                                           snowflake userId = snowflake{});
        std::vector<TranscriptionData> getRecentTranscriptions(size_t limit = 100);

        // Statistics
        size_t getTranscriptionCount() const;
        size_t getSessionCount() const;
        size_t getTotalAudioFiles() const;
        uint64_t getTotalStorageSize() const;

        // Maintenance
        void cleanupOldData(const system_clock::time_point& cutoffTime);
        void optimizeStorage();
        bool validateDataIntegrity();

    private:
        std::string dataDirectory_;
        std::string transcriptionsFile_;
        std::string sessionsFile_;
        std::string audioDirectory_;
        
        std::vector<TranscriptionData> transcriptions_;
        std::vector<RecordingSession> sessions_;
        std::unordered_map<std::string, std::string> audioFileMap_;
        
        mutable std::mutex dataMutex_;
        
        // File I/O
        bool loadTranscriptions();
        bool saveTranscriptions();
        bool loadSessions();
        bool saveSessions();
        bool loadAudioFileMap();
        bool saveAudioFileMap();
        
        // JSON serialization
        std::string serializeTranscriptions() const;
        bool deserializeTranscriptions(const std::string& jsonData);
        std::string serializeSessions() const;
        bool deserializeSessions(const std::string& jsonData);
        std::string serializeAudioFileMap() const;
        bool deserializeAudioFileMap(const std::string& jsonData);
        
        // Utility functions
        void ensureDirectoriesExist();
        std::string generateTranscriptionId(const TranscriptionData& transcription);
        std::string generateSessionId(const RecordingSession& session);
        bool isValidTranscriptionId(const std::string& id) const;
        bool isValidSessionId(const std::string& id) const;
        
        // File management
        uint64_t getFileSize(const std::string& filePath) const;
        bool fileExists(const std::string& filePath) const;
        std::vector<std::string> listAudioFiles() const;
        
        // Search helpers
        bool matchesQuery(const TranscriptionData& transcription, const std::string& query) const;
        std::vector<std::string> tokenizeQuery(const std::string& query) const;
    };

} // namespace dvr