cmake_minimum_required(VERSION 3.20)
project(DiscordVoiceRecorder VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(Opus REQUIRED)
find_package(unofficial-sodium CONFIG REQUIRED)

# Find DiscordCoreAPI
set(DiscordCoreAPI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/DiscordCoreAPI" CACHE PATH "Path to DiscordCoreAPI")
add_subdirectory(${DiscordCoreAPI_DIR})

# Find additional dependencies for HTTP client and JSON
find_package(CURL REQUIRED)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/DiscordCoreAPI/Include)

# Source files
set(SOURCES
    src/main.cpp
    src/config/ConfigManager.cpp
    src/bot/DiscordBot.cpp
    src/audio/AudioRecorder.cpp
    src/audio/AudioProcessor.cpp
    src/transcription/GroqClient.cpp
    src/web/WebServer.cpp
    src/web/WebSocketHandler.cpp
    src/storage/DataStorage.cpp
    src/utils/Logger.cpp
    src/utils/Utils.cpp
)

# Header files
set(HEADERS
    include/config/ConfigManager.hpp
    include/bot/DiscordBot.hpp
    include/audio/AudioRecorder.hpp
    include/audio/AudioProcessor.hpp
    include/transcription/GroqClient.hpp
    include/web/WebServer.hpp
    include/web/WebSocketHandler.hpp
    include/storage/DataStorage.hpp
    include/utils/Logger.hpp
    include/utils/Utils.hpp
    include/common/Types.hpp
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Link libraries
target_link_libraries(${PROJECT_NAME} 
    DiscordCoreAPI
    OpenSSL::SSL 
    OpenSSL::Crypto
    Opus::opus
    unofficial-sodium::sodium
    CURL::libcurl
    pthread
)

# Compiler-specific options
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Install target
install(TARGETS ${PROJECT_NAME} DESTINATION bin)
install(FILES config/config.json DESTINATION etc/${PROJECT_NAME})
install(DIRECTORY web/static DESTINATION share/${PROJECT_NAME})