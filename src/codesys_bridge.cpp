#include "codesys_bridge.h"
#include "credentials.h"

// ╔════════════════════════════════════════════════════════════════╗
// ║  CODESYS Bridge Implementation - Dual Port                     ║
// ║  TCP Port-Forwarding für SPS-Programmierung über VPN          ║
// ║  Port 1217 (Gateway) + Port 11740 (Runtime)                   ║
// ╚════════════════════════════════════════════════════════════════╝

CodesysBridge::CodesysBridge() 
    : _serverGateway(nullptr),
      _serverRuntime(nullptr),
      _active(false),
      _totalBytes(0),
      _connectionCount(0) {
    
    // Alle Verbindungen initialisieren
    for (int i = 0; i < MAX_BRIDGE_CONNECTIONS * 2; i++) {
        _connections[i].active = false;
        _connections[i].lastActivity = 0;
        _connections[i].bytesForwarded = 0;
        _connections[i].targetPort = 0;
    }
}

bool CodesysBridge::begin(IPAddress spsIP) {
    Serial.println("\n╔══════════════════════════════════════╗");
    Serial.println("║      CODESYS Bridge Start            ║");
    Serial.println("║      Dual-Port: 1217 + 11740         ║");
    Serial.println("╚══════════════════════════════════════╝");
    
    _spsIP = spsIP;
    
    Serial.print("[BRIDGE] SPS-Adresse: ");
    Serial.println(_spsIP);
    
    // SPS-Erreichbarkeit testen (beide Ports)
    Serial.println("[BRIDGE] Teste Ports...");
    bool gatewayOK = testSPSConnection(CODESYS_GATEWAY_PORT);
    bool runtimeOK = testSPSConnection(CODESYS_RUNTIME_PORT);
    
    if (!gatewayOK && !runtimeOK) {
        Serial.println("[BRIDGE] WARNUNG: SPS nicht erreichbar!");
        Serial.println("[BRIDGE] Bridge wird trotzdem gestartet.");
    }
    
    return true;
}

void CodesysBridge::startListening() {
    // Gateway Server (Port 1217)
    if (_serverGateway != nullptr) {
        delete _serverGateway;
    }
    _serverGateway = new WiFiServer(CODESYS_GATEWAY_PORT);
    _serverGateway->begin();
    
    // Runtime Server (Port 11740)
    if (_serverRuntime != nullptr) {
        delete _serverRuntime;
    }
    _serverRuntime = new WiFiServer(CODESYS_RUNTIME_PORT);
    _serverRuntime->begin();
    
    _active = true;
    
    Serial.println("[BRIDGE] ✓ Listening auf Port 1217  (Gateway)");
    Serial.println("[BRIDGE] ✓ Listening auf Port 11740 (Runtime)");
    Serial.println("[BRIDGE] Warte auf CODESYS-Verbindungen...");
}

void CodesysBridge::stopListening() {
    if (_serverGateway != nullptr) {
        _serverGateway->stop();
    }
    if (_serverRuntime != nullptr) {
        _serverRuntime->stop();
    }
    _active = false;
    Serial.println("[BRIDGE] Server gestoppt");
}

int CodesysBridge::findFreeConnectionSlot() {
    for (int i = 0; i < MAX_BRIDGE_CONNECTIONS * 2; i++) {
        if (!_connections[i].active) {
            return i;
        }
    }
    return -1;
}

void CodesysBridge::handleNewConnection(WiFiServer* server, uint16_t targetPort) {
    if (server == nullptr || !server->hasClient()) {
        return;
    }
    
    int slot = findFreeConnectionSlot();
    if (slot < 0) {
        Serial.println("[BRIDGE] Keine freien Slots! Verbindung abgelehnt.");
        WiFiClient rejected = server->available();
        rejected.stop();
        return;
    }
    
    BridgeConnection& conn = _connections[slot];
    conn.vpnClient = server->available();
    conn.targetPort = targetPort;
    
    const char* portName = (targetPort == CODESYS_GATEWAY_PORT) ? "Gateway" : "Runtime";
    
    Serial.print("[BRIDGE] Neue ");
    Serial.print(portName);
    Serial.print("-Verbindung von: ");
    Serial.println(conn.vpnClient.remoteIP());
    
    // Verbindung zur SPS aufbauen
    Serial.print("[BRIDGE] Verbinde zu SPS ");
    Serial.print(_spsIP);
    Serial.print(":");
    Serial.println(targetPort);
    
    if (conn.localClient.connect(_spsIP, targetPort)) {
        conn.active = true;
        conn.lastActivity = millis();
        conn.bytesForwarded = 0;
        _connectionCount++;
        
        Serial.print("[BRIDGE] ✓ ");
        Serial.print(portName);
        Serial.print(" Bridge aktiv [Slot ");
        Serial.print(slot);
        Serial.println("]");
    } else {
        Serial.print("[BRIDGE] ✗ ");
        Serial.print(portName);
        Serial.println("-Verbindung zur SPS fehlgeschlagen!");
        conn.vpnClient.stop();
        conn.active = false;
    }
}

void CodesysBridge::forwardData(int index) {
    BridgeConnection& conn = _connections[index];
    
    if (!conn.active) return;
    
    // Prüfen ob beide Verbindungen noch aktiv
    if (!conn.vpnClient.connected() || !conn.localClient.connected()) {
        closeConnection(index);
        return;
    }
    
    uint8_t buffer[FORWARD_BUFFER_SIZE];
    
    // VPN -> SPS (Laptop -> SPS)
    while (conn.vpnClient.available()) {
        int bytes = conn.vpnClient.read(buffer, FORWARD_BUFFER_SIZE);
        if (bytes > 0) {
            conn.localClient.write(buffer, bytes);
            conn.bytesForwarded += bytes;
            _totalBytes += bytes;
            conn.lastActivity = millis();
        }
    }
    
    // SPS -> VPN (SPS -> Laptop)
    while (conn.localClient.available()) {
        int bytes = conn.localClient.read(buffer, FORWARD_BUFFER_SIZE);
        if (bytes > 0) {
            conn.vpnClient.write(buffer, bytes);
            conn.bytesForwarded += bytes;
            _totalBytes += bytes;
            conn.lastActivity = millis();
        }
    }
}

void CodesysBridge::closeConnection(int index) {
    BridgeConnection& conn = _connections[index];
    
    if (conn.active) {
        const char* portName = (conn.targetPort == CODESYS_GATEWAY_PORT) ? "Gateway" : "Runtime";
        
        Serial.print("[BRIDGE] ");
        Serial.print(portName);
        Serial.print(" Verbindung geschlossen [Slot ");
        Serial.print(index);
        Serial.print("] - ");
        Serial.print(conn.bytesForwarded);
        Serial.println(" Bytes übertragen");
        
        conn.vpnClient.stop();
        conn.localClient.stop();
        conn.active = false;
    }
}

void CodesysBridge::cleanupInactiveConnections() {
    unsigned long now = millis();
    
    for (int i = 0; i < MAX_BRIDGE_CONNECTIONS * 2; i++) {
        if (_connections[i].active) {
            if (now - _connections[i].lastActivity > CONNECTION_TIMEOUT_MS) {
                Serial.print("[BRIDGE] Timeout [Slot ");
                Serial.print(i);
                Serial.println("]");
                closeConnection(i);
            }
        }
    }
}

void CodesysBridge::loop() {
    if (!_active) return;
    
    // Neue Verbindungen akzeptieren (beide Ports)
    handleNewConnection(_serverGateway, CODESYS_GATEWAY_PORT);
    handleNewConnection(_serverRuntime, CODESYS_RUNTIME_PORT);
    
    // Daten für alle aktiven Verbindungen weiterleiten
    for (int i = 0; i < MAX_BRIDGE_CONNECTIONS * 2; i++) {
        forwardData(i);
    }
    
    // Alte Verbindungen aufräumen (alle 30 Sekunden)
    static unsigned long lastCleanup = 0;
    if (millis() - lastCleanup > 30000) {
        lastCleanup = millis();
        cleanupInactiveConnections();
    }
}

bool CodesysBridge::testSPSConnection(uint16_t port) {
    Serial.print("[BRIDGE]   Port ");
    Serial.print(port);
    Serial.print(": ");
    
    WiFiClient testClient;
    bool success = testClient.connect(_spsIP, port);
    
    if (success) {
        Serial.println("OK ✓");
        testClient.stop();
        return true;
    }
    
    Serial.println("FEHLER ✗");
    return false;
}

bool CodesysBridge::isActive() {
    return _active;
}

int CodesysBridge::getActiveConnections() {
    int count = 0;
    for (int i = 0; i < MAX_BRIDGE_CONNECTIONS * 2; i++) {
        if (_connections[i].active) count++;
    }
    return count;
}

unsigned long CodesysBridge::getTotalBytesForwarded() {
    return _totalBytes;
}

void CodesysBridge::printStatus() {
    Serial.println("\n┌─── CODESYS Bridge Status ─────────────┐");
    Serial.print("│ Status:           ");
    Serial.println(_active ? "Aktiv ✓" : "Inaktiv ✗");
    Serial.println("│ Listen-Ports:     1217 + 11740");
    Serial.print("│ SPS-Ziel:         ");
    Serial.println(_spsIP);
    Serial.print("│ Aktive Verbind.:  ");
    Serial.print(getActiveConnections());
    Serial.print("/");
    Serial.println(MAX_BRIDGE_CONNECTIONS * 2);
    Serial.print("│ Gesamt Sessions:  ");
    Serial.println(_connectionCount);
    Serial.print("│ Bytes übertragen: ");
    Serial.println(_totalBytes);
    Serial.println("└────────────────────────────────────────┘");
}
