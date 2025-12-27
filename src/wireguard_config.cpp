#include "wireguard_config.h"
#include "credentials.h"
#include <time.h>

// ╔════════════════════════════════════════════════════════════════╗
// ║  WireGuard Manager Implementation                              ║
// ╚════════════════════════════════════════════════════════════════╝

WireGuardManager::WireGuardManager() 
    : _connected(false), 
      _autoReconnect(true),
      _connectTime(0), 
      _lastReconnectAttempt(0),
      _reconnectInterval(30000) {
    _localIP.fromString(WG_LOCAL_IP);
    _peerIP.fromString(WG_GATEWAY_IP);
}

bool WireGuardManager::validateConfig() {
    Serial.println("[WG] Validiere Konfiguration...");
    
    if (strlen(WG_PRIVATE_KEY) < 40) {
        Serial.println("[WG] FEHLER: Private Key nicht konfiguriert!");
        Serial.println("[WG] Bitte credentials.h bearbeiten!");
        return false;
    }
    if (strlen(WG_PEER_PUBLIC_KEY) < 40) {
        Serial.println("[WG] FEHLER: Peer Public Key nicht konfiguriert!");
        return false;
    }
    if (strlen(WG_ENDPOINT_HOST) < 3) {
        Serial.println("[WG] FEHLER: Endpoint Host nicht konfiguriert!");
        return false;
    }
    
    Serial.println("[WG] Konfiguration OK ✓");
    return true;
}

bool WireGuardManager::begin() {
    Serial.println("\n╔══════════════════════════════════════╗");
    Serial.println("║     WireGuard VPN Initialisierung    ║");
    Serial.println("╚══════════════════════════════════════╝");
    
    if (!validateConfig()) {
        return false;
    }
    
    Serial.print("[WG] Lokale VPN-IP:  ");
    Serial.println(_localIP);
    Serial.print("[WG] Peer VPN-IP:    ");
    Serial.println(_peerIP);
    Serial.print("[WG] Endpoint:       ");
    Serial.print(WG_ENDPOINT_HOST);
    Serial.print(":");
    Serial.println(WG_ENDPOINT_PORT);
    
    return true;
}

bool WireGuardManager::connect() {
    Serial.println("[WG] Starte WireGuard-Verbindung...");
    
    // Zeit muss synchronisiert sein für WireGuard Handshake
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        Serial.println("[WG] WARNUNG: Systemzeit nicht synchronisiert!");
        Serial.println("[WG] WireGuard Handshake könnte fehlschlagen!");
    } else {
        Serial.print("[WG] Systemzeit: ");
        Serial.println(&timeinfo, "%d.%m.%Y %H:%M:%S");
    }
    
    // WireGuard Interface initialisieren
    Serial.println("[WG] Initialisiere WireGuard Interface...");
    
    _wg.begin(
        _localIP,                    // Lokale IP im VPN-Tunnel
        WG_PRIVATE_KEY,              // Unser Private Key
        WG_ENDPOINT_HOST,            // Cloud-Server Hostname/IP
        WG_PEER_PUBLIC_KEY,          // Cloud-Server Public Key
        WG_ENDPOINT_PORT             // WireGuard Port (51820)
    );
    
    // Warten auf Handshake
    Serial.println("[WG] Warte auf Handshake mit Server...");
    
    int timeout = 30;
    while (timeout > 0) {
        delay(1000);
        
        if (_wg.is_initialized()) {
            _connected = true;
            _connectTime = millis();
            
            Serial.println();
            Serial.println("[WG] ✓ WireGuard Tunnel AKTIV!");
            Serial.print("[WG] Tunnel-IP:      ");
            Serial.println(_localIP);
            Serial.print("[WG] Verbunden mit:  ");
            Serial.println(WG_ENDPOINT_HOST);
            
            return true;
        }
        
        Serial.print(".");
        timeout--;
    }
    
    Serial.println();
    Serial.println("[WG] ✗ Verbindung fehlgeschlagen (Timeout)");
    Serial.println("[WG] Mögliche Ursachen:");
    Serial.println("     - Cloud-Server nicht erreichbar");
    Serial.println("     - Falsche Keys konfiguriert");
    Serial.println("     - Firewall blockiert UDP 51820");
    Serial.println("     - Peer nicht auf Server konfiguriert");
    
    return false;
}

void WireGuardManager::disconnect() {
    if (_connected) {
        _wg.end();
        _connected = false;
        Serial.println("[WG] Tunnel getrennt");
    }
}

bool WireGuardManager::isConnected() {
    if (!_connected) return false;
    return _wg.is_initialized();
}

IPAddress WireGuardManager::getLocalIP() {
    return _localIP;
}

IPAddress WireGuardManager::getPeerIP() {
    return _peerIP;
}

unsigned long WireGuardManager::getUptime() {
    if (!_connected) return 0;
    return (millis() - _connectTime) / 1000;
}

void WireGuardManager::enableAutoReconnect(bool enable) {
    _autoReconnect = enable;
}

void WireGuardManager::attemptReconnect() {
    if (!_autoReconnect) return;
    
    if (millis() - _lastReconnectAttempt > _reconnectInterval) {
        _lastReconnectAttempt = millis();
        Serial.println("[WG] Versuche Reconnect...");
        connect();
    }
}

void WireGuardManager::loop() {
    // Verbindungsstatus überwachen
    if (_connected && !_wg.is_initialized()) {
        Serial.println("[WG] WARNUNG: Tunnel verloren!");
        _connected = false;
    }
    
    // Auto-Reconnect bei Verbindungsverlust
    if (!_connected && _autoReconnect) {
        attemptReconnect();
    }
}

void WireGuardManager::printStatus() {
    Serial.println("\n┌─── WireGuard VPN Status ──────────────┐");
    Serial.print("│ Status:       ");
    Serial.println(isConnected() ? "VERBUNDEN ✓" : "GETRENNT ✗");
    
    if (isConnected()) {
        Serial.print("│ Tunnel-IP:    ");
        Serial.println(_localIP);
        Serial.print("│ Peer-IP:      ");
        Serial.println(_peerIP);
        
        unsigned long uptime = getUptime();
        Serial.print("│ Uptime:       ");
        Serial.print(uptime / 3600);
        Serial.print("h ");
        Serial.print((uptime % 3600) / 60);
        Serial.print("m ");
        Serial.print(uptime % 60);
        Serial.println("s");
    }
    
    Serial.print("│ Endpoint:     ");
    Serial.print(WG_ENDPOINT_HOST);
    Serial.print(":");
    Serial.println(WG_ENDPOINT_PORT);
    Serial.print("│ Auto-Reconnect: ");
    Serial.println(_autoReconnect ? "Aktiviert" : "Deaktiviert");
    Serial.println("└────────────────────────────────────────┘");
}