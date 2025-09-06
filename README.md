# Discord Voice Recorder & Transcription System

A comprehensive Discord bot system that records voice conversations in Discord channels and provides real-time transcription using Groq's Whisper-large-v3-turbo model. Features a modern web interface for live transcription viewing and management.

## 🚀 Features

### Core Bot Functionality
- **Voice Channel Management**: Automatically join/leave voice channels with bot commands
- **Individual User Recording**: Records each user's voice separately (not mixed audio)
- **Stable Connections**: Handles reconnection scenarios and maintains stable voice connections
- **Multi-Channel Support**: Supports multiple simultaneous voice channels across different servers

### Audio Processing Options
- **Option A**: Transcribe audio using Whisper-large-v3-turbo and delete audio files after transcription
- **Option B**: Transcribe audio and store both transcription and original audio files with proper linking
- **Configurable Settings**: Easy switching between processing modes via configuration
- **Format Support**: Handles various audio formats with automatic conversion for Whisper compatibility

### Real-time Web Interface
- **Live Transcriptions**: Real-time display of transcriptions as they're processed
- **Speaker Identification**: Shows Discord username/nickname for each transcription
- **Modern UI**: Clean, responsive interface optimized for conversation following
- **Moderation Features**: Hide/show specific users' transcriptions
- **Export Functionality**: Export transcriptions in JSON format

### Technical Specifications
- **DiscordCoreAPI Integration**: Built with the high-performance DiscordCoreAPI C++ library
- **Groq API Integration**: Uses Groq's Whisper-large-v3-turbo for fast, accurate transcription
- **Robust Error Handling**: Comprehensive error handling for API failures and network issues
- **Smart File Management**: Organized storage with timestamp, user ID, and channel ID naming
- **Comprehensive Logging**: Detailed logging for debugging and monitoring

## 📋 Prerequisites

### System Requirements
- **Operating System**: Windows 10+, Ubuntu 20.04+, or macOS 10.15+
- **Compiler**: C++20 compatible compiler (GCC 13+, Clang 18+, or MSVC 2022)
- **CMake**: Version 3.20 or higher
- **Memory**: Minimum 4GB RAM (8GB recommended for multiple channels)
- **Storage**: At least 10GB free space for audio files and transcriptions

### Dependencies
The following dependencies are required and can be installed via vcpkg:

```bash
# Core dependencies
vcpkg install discordcoreapi:x64-linux  # or x64-windows
vcpkg install openssl:x64-linux
vcpkg install opus:x64-linux
vcpkg install libsodium:x64-linux
vcpkg install curl:x64-linux
```

### API Keys Required
1. **Discord Bot Token**: Create a bot at [Discord Developer Portal](https://discord.com/developers/applications)
2. **Groq API Key**: Sign up at [Groq Console](https://console.groq.com/) for Whisper API access

## 🛠️ Installation

### 1. Clone the Repository
```bash
git clone <repository-url>
cd discord-voice-recorder
git submodule update --init --recursive
```

### 2. Install Dependencies

#### Using vcpkg (Recommended)
```bash
# Install vcpkg if not already installed
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
./bootstrap-vcpkg.sh  # or bootstrap-vcpkg.bat on Windows
./vcpkg integrate install

# Install dependencies
./vcpkg install discordcoreapi:x64-linux openssl:x64-linux opus:x64-linux libsodium:x64-linux curl:x64-linux
```

#### Manual Installation (Advanced)
If you prefer manual installation, ensure the following are installed:
- OpenSSL 3.0+
- Opus 1.3+
- libsodium 1.0.18+
- libcurl 7.68+
- DiscordCoreAPI (included as submodule)

### 3. Build the Project
```bash
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=[path-to-vcpkg]/scripts/buildsystems/vcpkg.cmake
cmake --build . --config Release
```

### 4. Configuration Setup
```bash
# Copy the example configuration
cp config/config.json config/config.json.backup
```

Edit `config/config.json` with your settings:

```json
{
  "discord": {
    "botToken": "YOUR_DISCORD_BOT_TOKEN_HERE",
    "applicationId": "YOUR_APPLICATION_ID_HERE",
    "autoJoinVoiceChannels": false,
    "allowedGuilds": [],
    "allowedChannels": []
  },
  "groq": {
    "apiKey": "YOUR_GROQ_API_KEY_HERE",
    "baseUrl": "https://api.groq.com/openai/v1",
    "model": "whisper-large-v3-turbo",
    "maxRetries": 3,
    "timeoutSeconds": 30
  },
  "audio": {
    "deleteAfterTranscription": true,
    "audioFormat": "wav",
    "sampleRate": 48000,
    "channels": 1,
    "bitDepth": 16,
    "storageDirectory": "data/audio",
    "maxRecordingDurationMinutes": 60
  },
  "web": {
    "host": "0.0.0.0",
    "port": 12000,
    "staticDirectory": "web/static",
    "templatesDirectory": "web/templates",
    "enableAuth": true,
    "authSecret": "CHANGE_THIS_TO_A_SECURE_RANDOM_STRING",
    "allowedOrigins": ["*"]
  },
  "logging": {
    "level": "INFO",
    "directory": "logs",
    "enableFileLogging": true,
    "enableConsoleLogging": true,
    "maxLogFileSizeMB": 100,
    "maxLogFiles": 10
  }
}
```

## 🚀 Usage

### 1. Start the Application
```bash
./DiscordVoiceRecorder --config config/config.json
```

### 2. Discord Bot Commands

The bot supports the following slash commands:

#### `/join [channel]`
Join a voice channel
- **channel** (optional): Specific voice channel to join. If not provided, joins your current voice channel.

#### `/leave`
Leave the current voice channel

#### `/start-recording`
Start recording in the current voice channel
- Begins individual user voice recording
- Creates a new recording session

#### `/stop-recording`
Stop recording in the current voice channel
- Ends the current recording session
- Processes any remaining audio

#### `/status`
Show current recording status
- Displays active sessions
- Shows connected voice channels
- Lists current voice users

### 3. Web Interface Access

1. **Open your browser** and navigate to `http://localhost:12000` (or your configured host/port)

2. **Authentication**: If authentication is enabled, enter your auth token (configured in `web.authSecret`)

3. **Live Transcriptions**: View real-time transcriptions as they appear

4. **Controls**:
   - **Auto-scroll**: Automatically scroll to new transcriptions
   - **Show timestamps**: Display timestamps for each transcription
   - **Show confidence**: Display confidence scores from Whisper
   - **Font size**: Adjust text size for readability
   - **Clear**: Clear all current transcriptions from view
   - **Export**: Download transcriptions as JSON

### 4. Bot Permissions Setup

Ensure your Discord bot has the following permissions:
- **View Channels**: To see voice channels
- **Connect**: To join voice channels
- **Speak**: To maintain voice connection
- **Use Voice Activity**: To detect when users are speaking
- **Use Slash Commands**: To register and respond to commands

## 📁 Project Structure

```
discord-voice-recorder/
├── CMakeLists.txt              # Build configuration
├── README.md                   # This file
├── config/
│   └── config.json            # Configuration file
├── include/                   # Header files
│   ├── common/
│   │   └── Types.hpp         # Common type definitions
│   ├── config/
│   │   └── ConfigManager.hpp # Configuration management
│   ├── bot/
│   │   └── DiscordBot.hpp    # Discord bot implementation
│   ├── audio/
│   │   ├── AudioRecorder.hpp # Voice recording functionality
│   │   └── AudioProcessor.hpp# Audio processing pipeline
│   ├── transcription/
│   │   └── GroqClient.hpp    # Groq API integration
│   ├── web/
│   │   ├── WebServer.hpp     # HTTP server
│   │   └── WebSocketHandler.hpp # WebSocket management
│   ├── storage/
│   │   └── DataStorage.hpp   # Data persistence
│   └── utils/
│       ├── Logger.hpp        # Logging system
│       └── Utils.hpp         # Utility functions
├── src/                      # Source files
│   ├── main.cpp             # Application entry point
│   └── [corresponding .cpp files]
├── web/                     # Web interface
│   └── static/
│       ├── index.html       # Main web page
│       ├── css/
│       │   └── style.css    # Styling
│       └── js/
│           └── app.js       # Frontend JavaScript
├── data/                    # Data storage
│   ├── audio/              # Audio files (if stored)
│   └── transcriptions/     # Transcription data
└── logs/                   # Application logs
```

## ⚙️ Configuration Options

### Discord Configuration
- **botToken**: Your Discord bot token
- **applicationId**: Your Discord application ID
- **autoJoinVoiceChannels**: Automatically join when invited
- **allowedGuilds**: Restrict bot to specific servers (empty = all)
- **allowedChannels**: Restrict bot to specific channels (empty = all)

### Groq Configuration
- **apiKey**: Your Groq API key
- **baseUrl**: Groq API endpoint (default is correct)
- **model**: Whisper model to use (whisper-large-v3-turbo recommended)
- **maxRetries**: Number of retry attempts for failed requests
- **timeoutSeconds**: Request timeout in seconds

### Audio Configuration
- **deleteAfterTranscription**: Delete audio files after transcription (Option A vs B)
- **audioFormat**: Output audio format (wav, mp3, ogg, flac)
- **sampleRate**: Audio sample rate (48000 recommended for Discord)
- **channels**: Number of audio channels (1 for mono, 2 for stereo)
- **bitDepth**: Audio bit depth (16 recommended)
- **storageDirectory**: Directory for audio file storage
- **maxRecordingDurationMinutes**: Maximum recording length per session

### Web Configuration
- **host**: Server bind address (0.0.0.0 for all interfaces)
- **port**: Server port (12000 default)
- **staticDirectory**: Static file directory
- **templatesDirectory**: Template directory
- **enableAuth**: Enable authentication requirement
- **authSecret**: Authentication secret key
- **allowedOrigins**: CORS allowed origins

### Logging Configuration
- **level**: Log level (DEBUG, INFO, WARNING, ERROR, CRITICAL)
- **directory**: Log file directory
- **enableFileLogging**: Write logs to files
- **enableConsoleLogging**: Write logs to console
- **maxLogFileSizeMB**: Maximum log file size before rotation
- **maxLogFiles**: Number of log files to keep

## 🔧 Troubleshooting

### Common Issues

#### Bot Won't Connect
1. **Check bot token**: Ensure the token is correct and the bot is enabled
2. **Check permissions**: Verify the bot has necessary Discord permissions
3. **Check network**: Ensure outbound connections to Discord are allowed

#### Audio Recording Issues
1. **Check voice permissions**: Bot needs Connect and Speak permissions
2. **Check channel limits**: Ensure the voice channel isn't full
3. **Check audio format**: Verify supported audio formats are configured

#### Transcription Failures
1. **Check Groq API key**: Ensure the API key is valid and has credits
2. **Check audio quality**: Very short or silent audio may fail transcription
3. **Check network**: Ensure outbound HTTPS connections to Groq are allowed

#### Web Interface Issues
1. **Check port availability**: Ensure the configured port isn't in use
2. **Check authentication**: Verify the auth token if authentication is enabled
3. **Check CORS settings**: Ensure allowed origins are configured correctly

### Debug Mode
Enable debug logging by setting the log level to "DEBUG" in the configuration:

```json
{
  "logging": {
    "level": "DEBUG"
  }
}
```

### Log Files
Check the log files in the configured logging directory for detailed error information:
- `discord_voice_recorder.log`: Current log file
- `discord_voice_recorder.log.1`: Previous log file (rotated)

## 🔒 Security Considerations

### API Key Security
- **Never commit API keys** to version control
- **Use environment variables** for sensitive configuration in production
- **Rotate keys regularly** and monitor usage

### Authentication
- **Change the default auth secret** to a strong, random string
- **Use HTTPS** in production environments
- **Restrict allowed origins** to trusted domains

### Privacy
- **Inform users** about voice recording in channels
- **Comply with local laws** regarding voice recording and data storage
- **Implement data retention policies** for stored audio and transcriptions

### Network Security
- **Use firewalls** to restrict access to the web interface
- **Monitor logs** for suspicious activity
- **Keep dependencies updated** for security patches

## 📊 Performance Optimization

### System Resources
- **CPU**: Transcription is CPU-intensive; consider dedicated cores
- **Memory**: Each active voice channel uses ~50-100MB RAM
- **Storage**: Audio files can be large; monitor disk space
- **Network**: Ensure stable internet for Discord and Groq API connections

### Scaling Considerations
- **Multiple Channels**: Each channel creates separate recording contexts
- **Concurrent Users**: Memory usage scales with active voice users
- **Transcription Queue**: Large backlogs may cause delays

### Optimization Tips
1. **Use Option A** (delete after transcription) to save storage
2. **Adjust audio quality** settings to balance quality vs. file size
3. **Monitor Groq API usage** to avoid rate limits
4. **Regular log rotation** to prevent disk space issues

## 🤝 Contributing

We welcome contributions! Please see our contributing guidelines:

1. **Fork the repository**
2. **Create a feature branch**: `git checkout -b feature/amazing-feature`
3. **Commit your changes**: `git commit -m 'Add amazing feature'`
4. **Push to the branch**: `git push origin feature/amazing-feature`
5. **Open a Pull Request**

### Development Setup
```bash
# Clone with development dependencies
git clone --recursive <repository-url>
cd discord-voice-recorder

# Install development dependencies
vcpkg install gtest:x64-linux  # for testing

# Build with tests
cmake .. -DBUILD_TESTS=ON
cmake --build . --config Debug
```

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## 🙏 Acknowledgments

- **DiscordCoreAPI**: High-performance Discord API library
- **Groq**: Fast Whisper transcription API
- **OpenAI**: Original Whisper model
- **Discord**: Platform and API

## 📞 Support

- **Issues**: Report bugs and request features via GitHub Issues
- **Documentation**: Check the wiki for additional documentation
- **Community**: Join our Discord server for community support

---

**Note**: This software is for educational and legitimate use only. Ensure compliance with Discord's Terms of Service and local laws regarding voice recording and data privacy.