#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <ETH.h>
#include <IPAddress.h>

// ╔════════════════════════════════════════════════════════════════╗
// ║  Network Manager für ESP32-EVB                                 ║
// ║  Verwaltet WiFi und Ethernet Verbindungen                      ║
// ╚════════════════════════════════════════════════════════════════╝

enum class ConnectionType {
    NONE,
    WIFI,
    ETHERNET,
    BOTH
};

enum class NetworkStatus {
    DISCONNECTED,
    CONNECTING,
    CONNECTED,
    ERROR
};

class NetworkManager {
public:
    NetworkManager();
    
    // Initialisierung
    bool begin();
    
    // WiFi Management
    bool connectWiFi(const char* ssid, const char* password, int timeout = 30);
    bool isWiFiConnected();
    IPAddress getWiFiIP();
    int getWiFiRSSI();
    
    // Ethernet Management
    bool initEthernet();
    bool initEthernetStatic();  // Mit statischer IP
    bool isEthernetConnected();
    IPAddress getEthernetIP();
    
    // Allgemeine Funktionen
    bool hasInternetConnection();
    ConnectionType getConnectionType();
    void printNetworkInfo();
    
    // Wartung
    void loop();
    void reconnect();
    
    // Callback für Ethernet-Events
    static void onEthernetEvent(WiFiEvent_t event);

private:
    static NetworkManager* _instance;
    
    bool _wifiConnected;
    bool _ethConnected;
    NetworkStatus _status;
    
    unsigned long _lastReconnectAttempt;
    int _reconnectInterval;
    
    void handleWiFiReconnect();
};

#endif // NETWORK_MANAGER_H