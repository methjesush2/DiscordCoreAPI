#pragma once

#include "common/Types.hpp"
#include <string>
#include <memory>
#include <future>
#include <curl/curl.h>

namespace dvr {

    struct TranscriptionRequest {
        std::string audioFilePath;
        snowflake userId;
        snowflake channelId;
        system_clock::time_point timestamp;
        std::string language = "auto";
        float temperature = 0.0f;
        bool enableTimestamps = true;
    };

    struct TranscriptionResponse {
        bool success = false;
        std::string text;
        std::string language;
        float confidence = 0.0f;
        std::vector<TranscriptionSegment> segments;
        std::string errorMessage;
    };

    struct TranscriptionSegment {
        float startTime;
        float endTime;
        std::string text;
        float confidence;
    };

    class GroqClient {
    public:
        GroqClient();
        ~GroqClient();

        bool initialize(const GroqConfig& config);
        void shutdown();

        // Synchronous transcription
        TranscriptionResponse transcribeAudio(const TranscriptionRequest& request);
        
        // Asynchronous transcription
        std::future<TranscriptionResponse> transcribeAudioAsync(const TranscriptionRequest& request);
        
        // Batch transcription
        std::vector<std::future<TranscriptionResponse>> transcribeBatch(
            const std::vector<TranscriptionRequest>& requests);

        // Health check
        bool isHealthy() const;
        std::string getLastError() const;

    private:
        struct CurlResponse {
            std::string data;
            long responseCode = 0;
            std::string contentType;
        };

        GroqConfig config_;
        CURL* curl_ = nullptr;
        struct curl_slist* headers_ = nullptr;
        mutable std::string lastError_;
        
        // HTTP client functions
        bool initializeCurl();
        void cleanupCurl();
        CurlResponse makeRequest(const std::string& url, const std::string& postData, 
                               const std::string& filePath = "");
        
        // Request building
        std::string buildTranscriptionRequest(const TranscriptionRequest& request);
        std::string buildMultipartData(const TranscriptionRequest& request, 
                                     const std::string& boundary);
        
        // Response parsing
        TranscriptionResponse parseTranscriptionResponse(const CurlResponse& response);
        std::vector<TranscriptionSegment> parseSegments(const std::string& segmentsJson);
        
        // Utility functions
        std::string generateBoundary();
        std::string encodeBase64(const std::vector<uint8_t>& data);
        std::vector<uint8_t> readAudioFile(const std::string& filePath);
        std::string getMimeType(const std::string& filePath);
        
        // Error handling
        void setLastError(const std::string& error);
        bool isRetryableError(long responseCode) const;
        
        // Callbacks for libcurl
        static size_t writeCallback(void* contents, size_t size, size_t nmemb, void* userp);
        static size_t readCallback(void* ptr, size_t size, size_t nmemb, void* userp);
    };

} // namespace dvr