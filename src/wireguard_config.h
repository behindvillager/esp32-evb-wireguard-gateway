#ifndef WIREGUARD_CONFIG_H
#define WIREGUARD_CONFIG_H

#include <Arduino.h>
#include <WireGuard-ESP32.h>
#include <IPAddress.h>

// ╔════════════════════════════════════════════════════════════════╗
// ║  WireGuard Manager für ESP32-EVB                               ║
// ║  Verwaltet VPN-Tunnel zum Cloud-Server                         ║
// ╚════════════════════════════════════════════════════════════════╝

class WireGuardManager {
public:
    WireGuardManager();
    
    // Initialisierung
    bool begin();
    
    // Verbindungsmanagement
    bool connect();
    void disconnect();
    bool isConnected();
    
    // Status-Informationen
    IPAddress getLocalIP();
    IPAddress getPeerIP();
    unsigned long getUptime();
    
    // Wartung
    void loop();
    void printStatus();
    
    // Reconnect bei Verbindungsverlust
    void enableAutoReconnect(bool enable);

private:
    WireGuard _wg;
    bool _connected;
    bool _autoReconnect;
    unsigned long _connectTime;
    unsigned long _lastReconnectAttempt;
    int _reconnectInterval;
    
    IPAddress _localIP;
    IPAddress _peerIP;
    
    bool validateConfig();
    void attemptReconnect();
};

#endif // WIREGUARD_CONFIG_H