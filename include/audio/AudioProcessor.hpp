#pragma once

#include "common/Types.hpp"
#include "transcription/GroqClient.hpp"
#include "storage/DataStorage.hpp"
#include <memory>
#include <thread>
#include <atomic>
#include <queue>
#include <mutex>
#include <condition_variable>

namespace dvr {

    class GroqClient;
    class DataStorage;
    class WebSocketHandler;

    struct ProcessingTask {
        AudioData audioData;
        std::string audioFilePath;
        bool deleteAfterTranscription;
        system_clock::time_point createdAt;
    };

    class AudioProcessor {
    public:
        AudioProcessor();
        ~AudioProcessor();

        bool initialize(const AudioConfig& config);
        void shutdown();

        // Audio processing
        void processAudioFile(const std::string& audioFilePath, const AudioData& metadata);
        void queueProcessingTask(const ProcessingTask& task);
        
        // Configuration
        void setGroqClient(std::shared_ptr<GroqClient> client);
        void setDataStorage(std::shared_ptr<DataStorage> storage);
        void setWebSocketHandler(std::shared_ptr<WebSocketHandler> handler);
        
        // Statistics
        size_t getQueueSize() const;
        size_t getProcessedCount() const;
        size_t getFailedCount() const;

    private:
        AudioConfig config_;
        std::shared_ptr<GroqClient> groqClient_;
        std::shared_ptr<DataStorage> dataStorage_;
        std::shared_ptr<WebSocketHandler> webSocketHandler_;
        
        std::queue<ProcessingTask> processingQueue_;
        std::mutex queueMutex_;
        std::condition_variable queueCondition_;
        
        std::vector<std::thread> workerThreads_;
        std::atomic<bool> shouldStop_{false};
        
        std::atomic<size_t> processedCount_{0};
        std::atomic<size_t> failedCount_{0};
        
        // Worker thread management
        void startWorkerThreads(size_t numThreads = 2);
        void stopWorkerThreads();
        void workerLoop();
        
        // Audio processing pipeline
        void processTask(const ProcessingTask& task);
        bool preprocessAudio(const std::string& audioFilePath, std::string& processedPath);
        TranscriptionResponse transcribeAudio(const std::string& audioFilePath, const AudioData& metadata);
        void postProcessTranscription(const TranscriptionResponse& response, const ProcessingTask& task);
        
        // Audio format handling
        bool isValidAudioFile(const std::string& filePath);
        bool convertAudioFormat(const std::string& inputPath, const std::string& outputPath);
        std::string getTemporaryFilePath(const std::string& originalPath);
        
        // File management
        void cleanupTemporaryFiles(const std::string& filePath);
        bool deleteAudioFile(const std::string& filePath);
        void moveToProcessedDirectory(const std::string& filePath);
        
        // Error handling
        void handleProcessingError(const ProcessingTask& task, const std::string& error);
        void retryTask(const ProcessingTask& task, int attemptCount = 0);
        
        // Utility functions
        std::string generateProcessedFileName(const AudioData& metadata);
        void ensureDirectoriesExist();
        bool isQueueFull() const;
        void logProcessingStats();
    };

} // namespace dvr