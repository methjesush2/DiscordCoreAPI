#pragma once

#include "common/Types.hpp"
#include "audio/AudioRecorder.hpp"
#include <discordcoreapi/Index.hpp>
#include <memory>
#include <unordered_map>
#include <mutex>

namespace dvr {

    class AudioRecorder;
    class WebSocketHandler;

    class DiscordBot {
    public:
        DiscordBot();
        ~DiscordBot();

        bool initialize(const DiscordConfig& config);
        void run();
        void shutdown();

        // Voice channel management
        bool joinVoiceChannel(snowflake guildId, snowflake channelId);
        bool leaveVoiceChannel(snowflake guildId);
        bool isInVoiceChannel(snowflake guildId) const;
        
        // Recording management
        bool startRecording(snowflake guildId, snowflake channelId);
        bool stopRecording(snowflake guildId);
        bool isRecording(snowflake guildId) const;
        
        // Session management
        std::vector<RecordingSession> getActiveSessions() const;
        RecordingSession* getSession(snowflake guildId);
        
        // User management
        std::vector<VoiceUserInfo> getVoiceUsers(snowflake guildId) const;
        
        // Web interface integration
        void setWebSocketHandler(std::shared_ptr<WebSocketHandler> handler);

    private:
        std::unique_ptr<discord_core_api::discord_core_client> discordClient_;
        std::shared_ptr<WebSocketHandler> webSocketHandler_;
        std::unique_ptr<AudioRecorder> audioRecorder_;
        
        DiscordConfig config_;
        std::unordered_map<uint64_t, std::unique_ptr<RecordingSession>> activeSessions_;
        std::unordered_map<uint64_t, std::unique_ptr<discord_core_api::voice_connection>> voiceConnections_;
        
        mutable std::mutex sessionsMutex_;
        mutable std::mutex connectionsMutex_;
        
        bool isRunning_ = false;
        
        // Event handlers
        void setupEventHandlers();
        void onReady(discord_core_api::on_ready_data eventData);
        void onVoiceStateUpdate(discord_core_api::on_voice_state_update_data eventData);
        void onInteractionCreate(discord_core_api::on_interaction_creation_data eventData);
        void onMessageCreate(discord_core_api::on_message_creation_data eventData);
        
        // Command handlers
        void handleJoinCommand(discord_core_api::interaction_data& interaction);
        void handleLeaveCommand(discord_core_api::interaction_data& interaction);
        void handleStartRecordingCommand(discord_core_api::interaction_data& interaction);
        void handleStopRecordingCommand(discord_core_api::interaction_data& interaction);
        void handleStatusCommand(discord_core_api::interaction_data& interaction);
        
        // Voice connection management
        void handleVoiceConnection(snowflake guildId, snowflake channelId);
        void cleanupVoiceConnection(snowflake guildId);
        
        // Session management
        void createSession(snowflake guildId, snowflake channelId);
        void updateSession(snowflake guildId);
        void removeSession(snowflake guildId);
        
        // User tracking
        void addUserToSession(snowflake guildId, const discord_core_api::voice_state_data& voiceState);
        void removeUserFromSession(snowflake guildId, snowflake userId);
        void updateUserActivity(snowflake guildId, snowflake userId);
        
        // Utility functions
        std::string generateSessionId();
        bool isChannelAllowed(snowflake channelId) const;
        bool isGuildAllowed(snowflake guildId) const;
        discord_core_api::embed_data createStatusEmbed(const RecordingSession& session) const;
        discord_core_api::embed_data createErrorEmbed(const std::string& error) const;
        
        // Application commands setup
        void registerApplicationCommands();
        std::vector<discord_core_api::application_command_data> createApplicationCommands();
    };

} // namespace dvr