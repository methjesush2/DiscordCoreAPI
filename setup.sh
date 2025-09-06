#!/bin/bash

# Discord Voice Recorder Setup Script
# This script helps set up the development environment

set -e

echo "🎤 Discord Voice Recorder Setup Script"
echo "======================================"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Function to print colored output
print_status() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Check if running on supported OS
check_os() {
    print_status "Checking operating system..."
    
    if [[ "$OSTYPE" == "linux-gnu"* ]]; then
        OS="linux"
        print_success "Linux detected"
    elif [[ "$OSTYPE" == "darwin"* ]]; then
        OS="macos"
        print_success "macOS detected"
    else
        print_error "Unsupported operating system: $OSTYPE"
        print_error "This script supports Linux and macOS only"
        exit 1
    fi
}

# Check for required tools
check_dependencies() {
    print_status "Checking dependencies..."
    
    local missing_deps=()
    
    # Check for essential tools
    for cmd in git cmake curl; do
        if ! command -v $cmd &> /dev/null; then
            missing_deps+=($cmd)
        fi
    done
    
    if [ ${#missing_deps[@]} -ne 0 ]; then
        print_error "Missing required dependencies: ${missing_deps[*]}"
        print_status "Please install the missing dependencies and run this script again"
        
        if [[ "$OS" == "linux" ]]; then
            print_status "On Ubuntu/Debian: sudo apt install ${missing_deps[*]}"
            print_status "On CentOS/RHEL: sudo yum install ${missing_deps[*]}"
        elif [[ "$OS" == "macos" ]]; then
            print_status "On macOS: brew install ${missing_deps[*]}"
        fi
        
        exit 1
    fi
    
    print_success "All required dependencies found"
}

# Install system dependencies
install_system_deps() {
    print_status "Installing system dependencies..."
    
    if [[ "$OS" == "linux" ]]; then
        if command -v apt &> /dev/null; then
            # Ubuntu/Debian
            print_status "Installing dependencies with apt..."
            sudo apt update
            sudo apt install -y \
                build-essential \
                cmake \
                git \
                pkg-config \
                libssl-dev \
                libopus-dev \
                libsodium-dev \
                libcurl4-openssl-dev \
                curl \
                wget \
                unzip
        elif command -v yum &> /dev/null; then
            # CentOS/RHEL
            print_status "Installing dependencies with yum..."
            sudo yum groupinstall -y "Development Tools"
            sudo yum install -y \
                cmake \
                git \
                pkgconfig \
                openssl-devel \
                opus-devel \
                libsodium-devel \
                libcurl-devel \
                curl \
                wget \
                unzip
        else
            print_warning "Unknown package manager. Please install dependencies manually."
        fi
    elif [[ "$OS" == "macos" ]]; then
        if command -v brew &> /dev/null; then
            print_status "Installing dependencies with Homebrew..."
            brew install cmake git pkg-config openssl opus libsodium curl wget
        else
            print_error "Homebrew not found. Please install Homebrew first:"
            print_status "/bin/bash -c \"\$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)\""
            exit 1
        fi
    fi
    
    print_success "System dependencies installed"
}

# Setup vcpkg
setup_vcpkg() {
    print_status "Setting up vcpkg..."
    
    if [ ! -d "vcpkg" ]; then
        print_status "Cloning vcpkg..."
        git clone https://github.com/Microsoft/vcpkg.git
    else
        print_status "vcpkg directory already exists, updating..."
        cd vcpkg
        git pull
        cd ..
    fi
    
    cd vcpkg
    
    if [[ "$OS" == "linux" ]] || [[ "$OS" == "macos" ]]; then
        ./bootstrap-vcpkg.sh
    fi
    
    ./vcpkg integrate install
    
    print_status "Installing C++ dependencies..."
    if [[ "$OS" == "linux" ]]; then
        ./vcpkg install discordcoreapi:x64-linux openssl:x64-linux opus:x64-linux libsodium:x64-linux curl:x64-linux
    elif [[ "$OS" == "macos" ]]; then
        ./vcpkg install discordcoreapi:x64-osx openssl:x64-osx opus:x64-osx libsodium:x64-osx curl:x64-osx
    fi
    
    cd ..
    print_success "vcpkg setup complete"
}

# Setup configuration
setup_config() {
    print_status "Setting up configuration..."
    
    if [ ! -f "config/config.json" ]; then
        if [ -f "config/config.json.example" ]; then
            cp config/config.json.example config/config.json
        fi
        print_warning "Please edit config/config.json with your Discord bot token and Groq API key"
    else
        print_status "Configuration file already exists"
    fi
    
    if [ ! -f ".env" ]; then
        if [ -f ".env.example" ]; then
            cp .env.example .env
        fi
        print_warning "Please edit .env with your environment variables"
    else
        print_status "Environment file already exists"
    fi
    
    print_success "Configuration setup complete"
}

# Build the project
build_project() {
    print_status "Building the project..."
    
    mkdir -p build
    cd build
    
    local cmake_args=""
    if [ -d "../vcpkg" ]; then
        cmake_args="-DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake"
    fi
    
    cmake .. $cmake_args -DCMAKE_BUILD_TYPE=Release
    cmake --build . --config Release
    
    cd ..
    print_success "Build complete"
}

# Create necessary directories
create_directories() {
    print_status "Creating necessary directories..."
    
    mkdir -p data/audio
    mkdir -p data/transcriptions
    mkdir -p logs
    
    print_success "Directories created"
}

# Main setup function
main() {
    echo
    print_status "Starting setup process..."
    echo
    
    check_os
    check_dependencies
    
    # Ask user what to install
    echo
    print_status "What would you like to do?"
    echo "1) Full setup (install system deps, vcpkg, build project)"
    echo "2) Install system dependencies only"
    echo "3) Setup vcpkg and build project only"
    echo "4) Build project only"
    echo "5) Setup configuration only"
    
    read -p "Enter your choice (1-5): " choice
    
    case $choice in
        1)
            install_system_deps
            setup_vcpkg
            setup_config
            create_directories
            build_project
            ;;
        2)
            install_system_deps
            ;;
        3)
            setup_vcpkg
            setup_config
            create_directories
            build_project
            ;;
        4)
            create_directories
            build_project
            ;;
        5)
            setup_config
            create_directories
            ;;
        *)
            print_error "Invalid choice"
            exit 1
            ;;
    esac
    
    echo
    print_success "Setup complete!"
    echo
    print_status "Next steps:"
    print_status "1. Edit config/config.json with your Discord bot token and Groq API key"
    print_status "2. Edit .env with your environment variables (if using Docker)"
    print_status "3. Run the application: ./build/DiscordVoiceRecorder --config config/config.json"
    print_status "4. Or use Docker: docker-compose up -d"
    echo
    print_status "For more information, see README.md and DEPLOYMENT.md"
}

# Run main function
main "$@"