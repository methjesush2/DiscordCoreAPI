# Deployment Guide

This guide covers deploying the Discord Voice Recorder system in various environments.

## 🐳 Docker Deployment (Recommended)

### Dockerfile
Create a `Dockerfile` in the project root:

```dockerfile
FROM ubuntu:22.04

# Install system dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libssl-dev \
    libopus-dev \
    libsodium-dev \
    libcurl4-openssl-dev \
    && rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /app

# Copy source code
COPY . .

# Build the application
RUN mkdir build && cd build && \
    cmake .. -DCMAKE_BUILD_TYPE=Release && \
    cmake --build . --config Release

# Create data directories
RUN mkdir -p data/audio data/transcriptions logs

# Expose web interface port
EXPOSE 12000

# Run the application
CMD ["./build/DiscordVoiceRecorder", "--config", "config/config.json"]
```

### Docker Compose
Create a `docker-compose.yml`:

```yaml
version: '3.8'

services:
  discord-voice-recorder:
    build: .
    ports:
      - "12000:12000"
    volumes:
      - ./config:/app/config
      - ./data:/app/data
      - ./logs:/app/logs
      - ./web:/app/web
    environment:
      - DISCORD_BOT_TOKEN=${DISCORD_BOT_TOKEN}
      - GROQ_API_KEY=${GROQ_API_KEY}
      - WEB_AUTH_SECRET=${WEB_AUTH_SECRET}
    restart: unless-stopped
    healthcheck:
      test: ["CMD", "curl", "-f", "http://localhost:12000/api/health"]
      interval: 30s
      timeout: 10s
      retries: 3
```

### Environment Variables
Create a `.env` file:

```bash
DISCORD_BOT_TOKEN=your_discord_bot_token_here
GROQ_API_KEY=your_groq_api_key_here
WEB_AUTH_SECRET=your_secure_random_string_here
```

### Deploy with Docker Compose
```bash
# Build and start
docker-compose up -d

# View logs
docker-compose logs -f

# Stop
docker-compose down
```

## ☁️ Cloud Deployment

### AWS EC2 Deployment

#### 1. Launch EC2 Instance
- **Instance Type**: t3.medium or larger (2+ vCPU, 4+ GB RAM)
- **OS**: Ubuntu 22.04 LTS
- **Storage**: 20+ GB SSD
- **Security Group**: Allow inbound on port 12000 (or your configured port)

#### 2. Setup Script
```bash
#!/bin/bash
# setup.sh - Run on EC2 instance

# Update system
sudo apt update && sudo apt upgrade -y

# Install Docker
curl -fsSL https://get.docker.com -o get-docker.sh
sudo sh get-docker.sh
sudo usermod -aG docker ubuntu

# Install Docker Compose
sudo curl -L "https://github.com/docker/compose/releases/download/v2.20.0/docker-compose-$(uname -s)-$(uname -m)" -o /usr/local/bin/docker-compose
sudo chmod +x /usr/local/bin/docker-compose

# Clone repository
git clone <your-repo-url> discord-voice-recorder
cd discord-voice-recorder

# Setup configuration
cp config/config.json.example config/config.json
# Edit config/config.json with your settings

# Create .env file
cat > .env << EOF
DISCORD_BOT_TOKEN=your_token_here
GROQ_API_KEY=your_key_here
WEB_AUTH_SECRET=$(openssl rand -base64 32)
EOF

# Deploy
docker-compose up -d
```

#### 3. SSL/HTTPS Setup with Nginx
```bash
# Install Nginx
sudo apt install nginx certbot python3-certbot-nginx -y

# Create Nginx config
sudo tee /etc/nginx/sites-available/discord-voice-recorder << EOF
server {
    listen 80;
    server_name your-domain.com;

    location / {
        proxy_pass http://localhost:12000;
        proxy_http_version 1.1;
        proxy_set_header Upgrade \$http_upgrade;
        proxy_set_header Connection 'upgrade';
        proxy_set_header Host \$host;
        proxy_set_header X-Real-IP \$remote_addr;
        proxy_set_header X-Forwarded-For \$proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto \$scheme;
        proxy_cache_bypass \$http_upgrade;
    }

    location /ws {
        proxy_pass http://localhost:12000;
        proxy_http_version 1.1;
        proxy_set_header Upgrade \$http_upgrade;
        proxy_set_header Connection "upgrade";
        proxy_set_header Host \$host;
        proxy_set_header X-Real-IP \$remote_addr;
        proxy_set_header X-Forwarded-For \$proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto \$scheme;
    }
}
EOF

# Enable site
sudo ln -s /etc/nginx/sites-available/discord-voice-recorder /etc/nginx/sites-enabled/
sudo nginx -t
sudo systemctl reload nginx

# Get SSL certificate
sudo certbot --nginx -d your-domain.com
```

### Google Cloud Platform (GCP)

#### 1. Create VM Instance
```bash
# Create instance
gcloud compute instances create discord-voice-recorder \
    --zone=us-central1-a \
    --machine-type=e2-standard-2 \
    --image-family=ubuntu-2204-lts \
    --image-project=ubuntu-os-cloud \
    --boot-disk-size=20GB \
    --tags=discord-voice-recorder

# Create firewall rule
gcloud compute firewall-rules create allow-discord-voice-recorder \
    --allow tcp:12000 \
    --source-ranges 0.0.0.0/0 \
    --target-tags discord-voice-recorder
```

#### 2. Deploy Application
```bash
# SSH to instance
gcloud compute ssh discord-voice-recorder --zone=us-central1-a

# Run setup script (same as AWS)
```

### Azure Deployment

#### 1. Create VM
```bash
# Create resource group
az group create --name discord-voice-recorder-rg --location eastus

# Create VM
az vm create \
    --resource-group discord-voice-recorder-rg \
    --name discord-voice-recorder-vm \
    --image Ubuntu2204 \
    --size Standard_B2s \
    --admin-username azureuser \
    --generate-ssh-keys

# Open port
az vm open-port \
    --resource-group discord-voice-recorder-rg \
    --name discord-voice-recorder-vm \
    --port 12000
```

## 🖥️ VPS/Dedicated Server Deployment

### System Requirements
- **OS**: Ubuntu 20.04+ / CentOS 8+ / Debian 11+
- **CPU**: 2+ cores
- **RAM**: 4+ GB
- **Storage**: 20+ GB SSD
- **Network**: Stable internet connection

### Manual Installation

#### 1. System Setup
```bash
# Update system
sudo apt update && sudo apt upgrade -y

# Install dependencies
sudo apt install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libssl-dev \
    libopus-dev \
    libsodium-dev \
    libcurl4-openssl-dev \
    nginx \
    certbot \
    python3-certbot-nginx
```

#### 2. Build Application
```bash
# Clone repository
git clone <your-repo-url> /opt/discord-voice-recorder
cd /opt/discord-voice-recorder

# Install vcpkg
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
./bootstrap-vcpkg.sh
./vcpkg integrate install

# Install dependencies
./vcpkg install discordcoreapi:x64-linux openssl:x64-linux opus:x64-linux libsodium:x64-linux curl:x64-linux

# Build
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

#### 3. Create System Service
```bash
# Create service user
sudo useradd --system --shell /bin/false --home /opt/discord-voice-recorder discord-voice-recorder

# Set permissions
sudo chown -R discord-voice-recorder:discord-voice-recorder /opt/discord-voice-recorder
sudo chmod +x /opt/discord-voice-recorder/build/DiscordVoiceRecorder

# Create systemd service
sudo tee /etc/systemd/system/discord-voice-recorder.service << EOF
[Unit]
Description=Discord Voice Recorder
After=network.target

[Service]
Type=simple
User=discord-voice-recorder
Group=discord-voice-recorder
WorkingDirectory=/opt/discord-voice-recorder
ExecStart=/opt/discord-voice-recorder/build/DiscordVoiceRecorder --config /opt/discord-voice-recorder/config/config.json
Restart=always
RestartSec=10

# Security settings
NoNewPrivileges=true
PrivateTmp=true
ProtectSystem=strict
ProtectHome=true
ReadWritePaths=/opt/discord-voice-recorder/data /opt/discord-voice-recorder/logs

[Install]
WantedBy=multi-user.target
EOF

# Enable and start service
sudo systemctl daemon-reload
sudo systemctl enable discord-voice-recorder
sudo systemctl start discord-voice-recorder
```

## 🔧 Production Configuration

### Security Hardening

#### 1. Firewall Configuration
```bash
# UFW (Ubuntu)
sudo ufw allow ssh
sudo ufw allow 80
sudo ufw allow 443
sudo ufw allow 12000  # or your configured port
sudo ufw enable

# iptables (alternative)
sudo iptables -A INPUT -p tcp --dport 22 -j ACCEPT
sudo iptables -A INPUT -p tcp --dport 80 -j ACCEPT
sudo iptables -A INPUT -p tcp --dport 443 -j ACCEPT
sudo iptables -A INPUT -p tcp --dport 12000 -j ACCEPT
sudo iptables -A INPUT -j DROP
```

#### 2. SSL/TLS Configuration
Update your configuration for HTTPS:

```json
{
  "web": {
    "host": "127.0.0.1",
    "port": 12000,
    "enableAuth": true,
    "authSecret": "your-secure-secret-here",
    "allowedOrigins": ["https://your-domain.com"]
  }
}
```

#### 3. Environment Variables
Use environment variables for sensitive data:

```bash
# /etc/environment
DISCORD_BOT_TOKEN=your_token_here
GROQ_API_KEY=your_key_here
WEB_AUTH_SECRET=your_secret_here
```

Update your configuration to use environment variables:

```json
{
  "discord": {
    "botToken": "${DISCORD_BOT_TOKEN}",
    "applicationId": "${DISCORD_APPLICATION_ID}"
  },
  "groq": {
    "apiKey": "${GROQ_API_KEY}"
  },
  "web": {
    "authSecret": "${WEB_AUTH_SECRET}"
  }
}
```

### Monitoring and Logging

#### 1. Log Rotation
```bash
# Create logrotate config
sudo tee /etc/logrotate.d/discord-voice-recorder << EOF
/opt/discord-voice-recorder/logs/*.log {
    daily
    missingok
    rotate 30
    compress
    delaycompress
    notifempty
    create 644 discord-voice-recorder discord-voice-recorder
    postrotate
        systemctl reload discord-voice-recorder
    endscript
}
EOF
```

#### 2. Health Monitoring
```bash
# Create health check script
sudo tee /usr/local/bin/discord-voice-recorder-health.sh << 'EOF'
#!/bin/bash
HEALTH_URL="http://localhost:12000/api/health"
RESPONSE=$(curl -s -o /dev/null -w "%{http_code}" "$HEALTH_URL")

if [ "$RESPONSE" != "200" ]; then
    echo "Health check failed: HTTP $RESPONSE"
    systemctl restart discord-voice-recorder
    exit 1
fi

echo "Health check passed"
exit 0
EOF

sudo chmod +x /usr/local/bin/discord-voice-recorder-health.sh

# Add to crontab
echo "*/5 * * * * /usr/local/bin/discord-voice-recorder-health.sh" | sudo crontab -
```

### Backup Strategy

#### 1. Configuration Backup
```bash
# Create backup script
sudo tee /usr/local/bin/backup-discord-voice-recorder.sh << 'EOF'
#!/bin/bash
BACKUP_DIR="/backup/discord-voice-recorder"
DATE=$(date +%Y%m%d_%H%M%S)

mkdir -p "$BACKUP_DIR"

# Backup configuration
tar -czf "$BACKUP_DIR/config_$DATE.tar.gz" -C /opt/discord-voice-recorder config/

# Backup data (if storing audio files)
if [ -d "/opt/discord-voice-recorder/data" ]; then
    tar -czf "$BACKUP_DIR/data_$DATE.tar.gz" -C /opt/discord-voice-recorder data/
fi

# Keep only last 7 days of backups
find "$BACKUP_DIR" -name "*.tar.gz" -mtime +7 -delete

echo "Backup completed: $DATE"
EOF

sudo chmod +x /usr/local/bin/backup-discord-voice-recorder.sh

# Schedule daily backups
echo "0 2 * * * /usr/local/bin/backup-discord-voice-recorder.sh" | sudo crontab -
```

## 📊 Performance Tuning

### System Optimization

#### 1. Kernel Parameters
```bash
# Add to /etc/sysctl.conf
echo "net.core.rmem_max = 16777216" | sudo tee -a /etc/sysctl.conf
echo "net.core.wmem_max = 16777216" | sudo tee -a /etc/sysctl.conf
echo "net.ipv4.tcp_rmem = 4096 87380 16777216" | sudo tee -a /etc/sysctl.conf
echo "net.ipv4.tcp_wmem = 4096 65536 16777216" | sudo tee -a /etc/sysctl.conf

sudo sysctl -p
```

#### 2. Application Limits
```bash
# Add to /etc/security/limits.conf
echo "discord-voice-recorder soft nofile 65536" | sudo tee -a /etc/security/limits.conf
echo "discord-voice-recorder hard nofile 65536" | sudo tee -a /etc/security/limits.conf
```

### Database Optimization (if using external DB)
If you extend the system to use a database:

```bash
# PostgreSQL optimization example
sudo tee -a /etc/postgresql/14/main/postgresql.conf << EOF
shared_buffers = 256MB
effective_cache_size = 1GB
maintenance_work_mem = 64MB
checkpoint_completion_target = 0.9
wal_buffers = 16MB
default_statistics_target = 100
random_page_cost = 1.1
effective_io_concurrency = 200
EOF
```

## 🚨 Troubleshooting

### Common Deployment Issues

#### 1. Port Already in Use
```bash
# Find process using port
sudo lsof -i :12000
sudo netstat -tulpn | grep :12000

# Kill process if needed
sudo kill -9 <PID>
```

#### 2. Permission Issues
```bash
# Fix ownership
sudo chown -R discord-voice-recorder:discord-voice-recorder /opt/discord-voice-recorder

# Fix permissions
sudo chmod -R 755 /opt/discord-voice-recorder
sudo chmod +x /opt/discord-voice-recorder/build/DiscordVoiceRecorder
```

#### 3. Service Won't Start
```bash
# Check service status
sudo systemctl status discord-voice-recorder

# View logs
sudo journalctl -u discord-voice-recorder -f

# Check configuration
sudo -u discord-voice-recorder /opt/discord-voice-recorder/build/DiscordVoiceRecorder --config /opt/discord-voice-recorder/config/config.json --validate
```

### Performance Issues

#### 1. High CPU Usage
- Reduce concurrent transcription workers
- Lower audio quality settings
- Enable audio file deletion after transcription

#### 2. High Memory Usage
- Limit maximum recording duration
- Reduce audio buffer sizes
- Monitor for memory leaks in logs

#### 3. Network Issues
- Check firewall rules
- Verify DNS resolution
- Test API connectivity manually

## 📈 Scaling

### Horizontal Scaling
For multiple servers or high load:

1. **Load Balancer**: Use Nginx or HAProxy
2. **Shared Storage**: NFS or cloud storage for audio files
3. **Database**: External PostgreSQL or MongoDB
4. **Message Queue**: Redis or RabbitMQ for transcription jobs

### Vertical Scaling
For single server optimization:

1. **CPU**: More cores for transcription processing
2. **RAM**: More memory for concurrent voice channels
3. **Storage**: SSD for faster audio file I/O
4. **Network**: Higher bandwidth for multiple Discord connections

---

This deployment guide covers most common scenarios. For specific requirements or issues, please refer to the main README or create an issue in the repository.