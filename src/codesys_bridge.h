#ifndef CODESYS_BRIDGE_H
#define CODESYS_BRIDGE_H

#include <Arduino.h>
#include <WiFi.h>
#include <IPAddress.h>

// ╔════════════════════════════════════════════════════════════════╗
// ║  CODESYS Bridge für SPS Remote-Wartung                         ║
// ║  Leitet CODESYS-Traffic vom VPN zur lokalen SPS weiter         ║
// ║  Dual-Port: Gateway (1217) + Runtime (11740)                   ║
// ╚════════════════════════════════════════════════════════════════╝

// CODESYS Standard-Ports
#define CODESYS_GATEWAY_PORT    1217    // CODESYS Gateway (Scan/Discovery)
#define CODESYS_RUNTIME_PORT    11740   // CODESYS Runtime (Programmierung)

// Maximale gleichzeitige Verbindungen PRO PORT
#define MAX_BRIDGE_CONNECTIONS  4

// Timeout für inaktive Verbindungen (5 Minuten)
#define CONNECTION_TIMEOUT_MS   300000

// Buffer-Größe für Datenweiterleitung
#define FORWARD_BUFFER_SIZE     1024

struct BridgeConnection {
    bool active;
    WiFiClient vpnClient;       // Verbindung vom VPN (Laptop)
    WiFiClient localClient;     // Verbindung zur SPS
    uint16_t targetPort;        // Ziel-Port auf SPS
    unsigned long lastActivity;
    unsigned long bytesForwarded;
};

class CodesysBridge {
public:
    CodesysBridge();
    
    // Initialisierung - jetzt mit Dual-Port Support
    bool begin(IPAddress spsIP);
    
    // Bridge-Funktionalität - startet BEIDE Ports
    void startListening();
    void stopListening();
    
    // Datenweiterleitung
    void loop();
    
    // Status
    bool isActive();
    int getActiveConnections();
    unsigned long getTotalBytesForwarded();
    void printStatus();
    
    // SPS-Erreichbarkeit testen
    bool testSPSConnection(uint16_t port);

private:
    WiFiServer* _serverGateway;     // Server für Port 1217
    WiFiServer* _serverRuntime;     // Server für Port 11740
    BridgeConnection _connections[MAX_BRIDGE_CONNECTIONS * 2];  // Doppelte Kapazität
    
    IPAddress _spsIP;
    
    bool _active;
    unsigned long _totalBytes;
    unsigned long _connectionCount;
    
    int findFreeConnectionSlot();
    void handleNewConnection(WiFiServer* server, uint16_t targetPort);
    void forwardData(int index);
    void closeConnection(int index);
    void cleanupInactiveConnections();
};

#endif // CODESYS_BRIDGE_H