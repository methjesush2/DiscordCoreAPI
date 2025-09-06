class DiscordVoiceRecorderApp {
    constructor() {
        this.websocket = null;
        this.isConnected = false;
        this.authToken = null;
        this.transcriptions = [];
        this.activeSessions = [];
        this.voiceUsers = [];
        this.settings = {
            autoScroll: true,
            showTimestamps: true,
            showConfidence: true,
            fontSize: 'medium'
        };
        
        this.init();
    }

    init() {
        this.loadSettings();
        this.setupEventListeners();
        this.checkAuthentication();
    }

    loadSettings() {
        const saved = localStorage.getItem('dvr-settings');
        if (saved) {
            this.settings = { ...this.settings, ...JSON.parse(saved) };
        }
        this.applySettings();
    }

    saveSettings() {
        localStorage.setItem('dvr-settings', JSON.stringify(this.settings));
    }

    applySettings() {
        document.getElementById('auto-scroll').checked = this.settings.autoScroll;
        document.getElementById('show-timestamps').checked = this.settings.showTimestamps;
        document.getElementById('show-confidence').checked = this.settings.showConfidence;
        document.getElementById('font-size').value = this.settings.fontSize;
        
        const container = document.getElementById('transcriptions-container');
        container.className = `transcriptions font-${this.settings.fontSize}`;
    }

    setupEventListeners() {
        // Settings controls
        document.getElementById('auto-scroll').addEventListener('change', (e) => {
            this.settings.autoScroll = e.target.checked;
            this.saveSettings();
        });

        document.getElementById('show-timestamps').addEventListener('change', (e) => {
            this.settings.showTimestamps = e.target.checked;
            this.saveSettings();
            this.renderTranscriptions();
        });

        document.getElementById('show-confidence').addEventListener('change', (e) => {
            this.settings.showConfidence = e.target.checked;
            this.saveSettings();
            this.renderTranscriptions();
        });

        document.getElementById('font-size').addEventListener('change', (e) => {
            this.settings.fontSize = e.target.value;
            this.saveSettings();
            this.applySettings();
        });

        // Control buttons
        document.getElementById('clear-transcriptions').addEventListener('click', () => {
            this.clearTranscriptions();
        });

        document.getElementById('export-transcriptions').addEventListener('click', () => {
            this.exportTranscriptions();
        });

        // Authentication modal
        document.getElementById('auth-submit').addEventListener('click', () => {
            this.handleAuthentication();
        });

        document.getElementById('auth-cancel').addEventListener('click', () => {
            this.hideAuthModal();
        });

        document.getElementById('auth-token').addEventListener('keypress', (e) => {
            if (e.key === 'Enter') {
                this.handleAuthentication();
            }
        });
    }

    checkAuthentication() {
        this.authToken = localStorage.getItem('dvr-auth-token');
        if (this.authToken) {
            this.connectWebSocket();
        } else {
            this.showAuthModal();
        }
    }

    showAuthModal() {
        document.getElementById('auth-modal').classList.add('show');
        document.getElementById('auth-token').focus();
    }

    hideAuthModal() {
        document.getElementById('auth-modal').classList.remove('show');
    }

    handleAuthentication() {
        const token = document.getElementById('auth-token').value.trim();
        if (!token) {
            this.showNotification('Please enter an authentication token', 'error');
            return;
        }

        this.authToken = token;
        localStorage.setItem('dvr-auth-token', token);
        this.hideAuthModal();
        this.connectWebSocket();
    }

    connectWebSocket() {
        const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
        const wsUrl = `${protocol}//${window.location.host}/ws`;
        
        this.updateConnectionStatus('connecting', 'Connecting...');
        
        try {
            this.websocket = new WebSocket(wsUrl);
            
            this.websocket.onopen = () => {
                this.isConnected = true;
                this.updateConnectionStatus('connected', 'Connected');
                this.showNotification('Connected to Discord Voice Recorder', 'success');
                
                // Send authentication
                this.sendMessage({
                    type: 'auth',
                    token: this.authToken
                });
            };

            this.websocket.onmessage = (event) => {
                try {
                    const message = JSON.parse(event.data);
                    this.handleWebSocketMessage(message);
                } catch (error) {
                    console.error('Error parsing WebSocket message:', error);
                }
            };

            this.websocket.onclose = (event) => {
                this.isConnected = false;
                this.updateConnectionStatus('disconnected', 'Disconnected');
                
                if (event.code === 1008) {
                    // Authentication failed
                    localStorage.removeItem('dvr-auth-token');
                    this.showNotification('Authentication failed. Please check your token.', 'error');
                    this.showAuthModal();
                } else {
                    this.showNotification('Connection lost. Attempting to reconnect...', 'warning');
                    // Attempt to reconnect after 3 seconds
                    setTimeout(() => this.connectWebSocket(), 3000);
                }
            };

            this.websocket.onerror = (error) => {
                console.error('WebSocket error:', error);
                this.showNotification('Connection error occurred', 'error');
            };

        } catch (error) {
            console.error('Failed to create WebSocket connection:', error);
            this.updateConnectionStatus('disconnected', 'Connection failed');
            this.showNotification('Failed to connect to server', 'error');
        }
    }

    sendMessage(message) {
        if (this.websocket && this.websocket.readyState === WebSocket.OPEN) {
            this.websocket.send(JSON.stringify(message));
        }
    }

    handleWebSocketMessage(message) {
        switch (message.type) {
            case 'TRANSCRIPTION_UPDATE':
                this.handleTranscriptionUpdate(message.data);
                break;
            case 'USER_JOINED':
                this.handleUserJoined(message.data);
                break;
            case 'USER_LEFT':
                this.handleUserLeft(message.data);
                break;
            case 'RECORDING_STATE_CHANGED':
                this.handleRecordingStateChanged(message.data);
                break;
            case 'ERROR_MESSAGE':
                this.showNotification(message.data.message || 'An error occurred', 'error');
                break;
            default:
                console.log('Unknown message type:', message.type);
        }
    }

    handleTranscriptionUpdate(data) {
        const transcription = {
            id: Date.now() + Math.random(),
            text: data.text,
            userId: data.userId,
            username: data.username || 'Unknown User',
            displayName: data.displayName || data.username || 'Unknown User',
            avatarUrl: data.avatarUrl,
            channelId: data.channelId,
            timestamp: new Date(data.timestamp),
            confidence: data.confidence || 0,
            language: data.language || 'en'
        };

        this.transcriptions.push(transcription);
        this.renderTranscriptions();
        
        if (this.settings.autoScroll) {
            this.scrollToBottom();
        }
    }

    handleUserJoined(data) {
        const user = {
            userId: data.userId,
            username: data.username,
            displayName: data.displayName || data.username,
            avatarUrl: data.avatarUrl,
            channelId: data.channelId,
            isSpeaking: false
        };

        // Remove existing user if present
        this.voiceUsers = this.voiceUsers.filter(u => u.userId !== user.userId);
        this.voiceUsers.push(user);
        
        this.renderVoiceUsers();
        this.showNotification(`${user.displayName} joined voice channel`, 'info');
    }

    handleUserLeft(data) {
        this.voiceUsers = this.voiceUsers.filter(u => u.userId !== data.userId);
        this.renderVoiceUsers();
        
        const user = this.voiceUsers.find(u => u.userId === data.userId);
        const displayName = user ? user.displayName : 'User';
        this.showNotification(`${displayName} left voice channel`, 'info');
    }

    handleRecordingStateChanged(data) {
        // Update or add session
        const existingIndex = this.activeSessions.findIndex(s => s.sessionId === data.sessionId);
        if (existingIndex >= 0) {
            this.activeSessions[existingIndex] = data;
        } else {
            this.activeSessions.push(data);
        }

        // Remove stopped sessions
        this.activeSessions = this.activeSessions.filter(s => s.state !== 'STOPPED');
        
        this.renderActiveSessions();
        
        const stateText = data.state === 'RECORDING' ? 'started' : 'stopped';
        this.showNotification(`Recording ${stateText} in ${data.channelName}`, 'info');
    }

    renderTranscriptions() {
        const container = document.getElementById('transcriptions-container');
        
        if (this.transcriptions.length === 0) {
            container.innerHTML = `
                <div class="welcome-message">
                    <i class="fas fa-microphone-alt"></i>
                    <h3>Welcome to Discord Voice Recorder</h3>
                    <p>Live transcriptions will appear here when voice recording is active.</p>
                    <p>Use Discord bot commands to start recording in voice channels.</p>
                </div>
            `;
            return;
        }

        const html = this.transcriptions.map(t => this.renderTranscriptionItem(t)).join('');
        container.innerHTML = html;
    }

    renderTranscriptionItem(transcription) {
        const timestamp = this.settings.showTimestamps ? 
            `<span class="transcription-timestamp">${this.formatTime(transcription.timestamp)}</span>` : '';
        
        const confidence = this.settings.showConfidence ? 
            `<span class="confidence-score ${this.getConfidenceClass(transcription.confidence)}">
                ${Math.round(transcription.confidence * 100)}%
            </span>` : '';

        const avatar = transcription.avatarUrl ? 
            `<img src="${transcription.avatarUrl}" alt="${transcription.displayName}" class="user-avatar">` :
            `<div class="user-avatar">${transcription.displayName.charAt(0).toUpperCase()}</div>`;

        return `
            <div class="transcription-item">
                <div class="transcription-header-info">
                    <div class="user-info-display">
                        ${avatar}
                        <span class="user-name-display">${this.escapeHtml(transcription.displayName)}</span>
                    </div>
                    ${timestamp}
                </div>
                <div class="transcription-text">${this.escapeHtml(transcription.text)}</div>
                <div class="transcription-meta">
                    <span class="language">${transcription.language.toUpperCase()}</span>
                    ${confidence}
                </div>
            </div>
        `;
    }

    renderActiveSessions() {
        const container = document.getElementById('active-sessions');
        
        if (this.activeSessions.length === 0) {
            container.innerHTML = '<div class="no-sessions">No active recording sessions</div>';
            return;
        }

        const html = this.activeSessions.map(session => `
            <div class="session-item ${session.state === 'RECORDING' ? 'recording' : ''}">
                <div class="session-name">${this.escapeHtml(session.channelName)}</div>
                <div class="session-info">
                    ${session.guildName} • ${session.state} • ${session.activeUsers.length} users
                </div>
            </div>
        `).join('');
        
        container.innerHTML = html;
    }

    renderVoiceUsers() {
        const container = document.getElementById('voice-users-list');
        
        if (this.voiceUsers.length === 0) {
            container.innerHTML = '<div class="no-users">No users in voice channels</div>';
            return;
        }

        const html = this.voiceUsers.map(user => `
            <div class="user-item ${user.isSpeaking ? 'speaking' : ''}">
                <div class="user-name">${this.escapeHtml(user.displayName)}</div>
                <div class="user-info">
                    ${user.isSpeaking ? 'Speaking' : 'In voice'}
                </div>
            </div>
        `).join('');
        
        container.innerHTML = html;
    }

    clearTranscriptions() {
        if (confirm('Are you sure you want to clear all transcriptions?')) {
            this.transcriptions = [];
            this.renderTranscriptions();
            this.showNotification('Transcriptions cleared', 'info');
        }
    }

    exportTranscriptions() {
        if (this.transcriptions.length === 0) {
            this.showNotification('No transcriptions to export', 'warning');
            return;
        }

        const data = this.transcriptions.map(t => ({
            timestamp: t.timestamp.toISOString(),
            user: t.displayName,
            text: t.text,
            confidence: t.confidence,
            language: t.language
        }));

        const blob = new Blob([JSON.stringify(data, null, 2)], { type: 'application/json' });
        const url = URL.createObjectURL(blob);
        
        const a = document.createElement('a');
        a.href = url;
        a.download = `transcriptions-${new Date().toISOString().split('T')[0]}.json`;
        document.body.appendChild(a);
        a.click();
        document.body.removeChild(a);
        URL.revokeObjectURL(url);
        
        this.showNotification('Transcriptions exported', 'success');
    }

    updateConnectionStatus(status, text) {
        const indicator = document.getElementById('connection-indicator');
        const textElement = document.getElementById('connection-text');
        
        indicator.className = `status-indicator ${status}`;
        textElement.textContent = text;
    }

    showNotification(message, type = 'info') {
        const container = document.getElementById('notification-container');
        const notification = document.createElement('div');
        notification.className = `notification ${type}`;
        
        notification.innerHTML = `
            <div class="notification-title">${this.getNotificationTitle(type)}</div>
            <div class="notification-message">${this.escapeHtml(message)}</div>
        `;
        
        container.appendChild(notification);
        
        // Auto-remove after 5 seconds
        setTimeout(() => {
            if (notification.parentNode) {
                notification.parentNode.removeChild(notification);
            }
        }, 5000);
    }

    getNotificationTitle(type) {
        switch (type) {
            case 'success': return 'Success';
            case 'error': return 'Error';
            case 'warning': return 'Warning';
            default: return 'Info';
        }
    }

    getConfidenceClass(confidence) {
        if (confidence >= 0.8) return 'high';
        if (confidence >= 0.6) return 'medium';
        return 'low';
    }

    formatTime(date) {
        return date.toLocaleTimeString('en-US', {
            hour12: false,
            hour: '2-digit',
            minute: '2-digit',
            second: '2-digit'
        });
    }

    scrollToBottom() {
        const container = document.getElementById('transcriptions-container');
        container.scrollTop = container.scrollHeight;
    }

    escapeHtml(text) {
        const div = document.createElement('div');
        div.textContent = text;
        return div.innerHTML;
    }
}

// Initialize the application when the DOM is loaded
document.addEventListener('DOMContentLoaded', () => {
    new DiscordVoiceRecorderApp();
});