#include "network_manager.h"
#include "credentials.h"

// ╔════════════════════════════════════════════════════════════════╗
// ║  Network Manager Implementation                                ║
// ║  Olimex ESP32-EVB-IND mit LAN8710A Ethernet PHY                ║
// ║  DUAL-STACK: WiFi für VPN, Ethernet für lokale SPS            ║
// ╚════════════════════════════════════════════════════════════════╝

// Ethernet PHY Konfiguration für ESP32-EVB-IND
// LAN8710A ist kompatibel mit LAN8720 Treiber
// Laut Olimex User Manual und Schematic:
// - PHY Address: 0
// - MDC: GPIO23
// - MDIO: GPIO18  
// - Clock: 50MHz von PHY auf GPIO0 (ETH_CLOCK_GPIO0_IN)
// - Power Pin: nicht verwendet (-1)
#define ETH_PHY_TYPE    ETH_PHY_LAN8720
#define ETH_PHY_ADDR    0
#define ETH_PHY_MDC     23
#define ETH_PHY_MDIO    18
#define ETH_PHY_POWER   -1
#define ETH_CLK_MODE    ETH_CLOCK_GPIO0_IN

// Statische Instanz für Callbacks
NetworkManager* NetworkManager::_instance = nullptr;

NetworkManager::NetworkManager() 
    : _wifiConnected(false), 
      _ethConnected(false),
      _status(NetworkStatus::DISCONNECTED),
      _lastReconnectAttempt(0),
      _reconnectInterval(30000) {
    _instance = this;
}

void NetworkManager::onEthernetEvent(WiFiEvent_t event) {
    if (_instance == nullptr) return;
    
    switch (event) {
        case ARDUINO_EVENT_ETH_START:
            Serial.println("[ETH] Ethernet gestartet");
            ETH.setHostname("esp32-evb-gateway");
            break;
            
        case ARDUINO_EVENT_ETH_CONNECTED:
            Serial.println("[ETH] Ethernet verbunden (Link Up)");
            break;
            
        case ARDUINO_EVENT_ETH_GOT_IP:
            Serial.print("[ETH] IP-Adresse: ");
            Serial.println(ETH.localIP());
            Serial.print("[ETH] Gateway:    ");
            Serial.println(ETH.gatewayIP());
            Serial.print("[ETH] Speed:      ");
            Serial.print(ETH.linkSpeed());
            Serial.println(" Mbps");
            _instance->_ethConnected = true;
            break;
            
        case ARDUINO_EVENT_ETH_DISCONNECTED:
            Serial.println("[ETH] Ethernet getrennt!");
            _instance->_ethConnected = false;
            break;
            
        case ARDUINO_EVENT_ETH_STOP:
            Serial.println("[ETH] Ethernet gestoppt");
            _instance->_ethConnected = false;
            break;
            
        default:
            break;
    }
}

bool NetworkManager::begin() {
    Serial.println("\n╔══════════════════════════════════════╗");
    Serial.println("║      Network Manager Start           ║");
    Serial.println("╚══════════════════════════════════════╝");
    
    // Event-Handler registrieren
    WiFi.onEvent(onEthernetEvent);
    
    return true;
}

bool NetworkManager::initEthernet() {
    Serial.println("[ETH] Initialisiere Ethernet (ESP32-EVB-IND / LAN8710A)...");
    Serial.println("[ETH] PHY: LAN8710A, Addr=0, MDC=23, MDIO=18");
    Serial.println("[ETH] Clock: GPIO0_IN (50MHz vom PHY)");
    
    // WICHTIG: Delay vor ETH.begin() laut Olimex FAQ!
    Serial.println("[ETH] Warte 2s für PHY-Stabilisierung...");
    delay(2000);
    
    Serial.println("[ETH] Starte ETH.begin()...");
    if (!ETH.begin(ETH_PHY_ADDR, ETH_PHY_POWER, ETH_PHY_MDC, 
                   ETH_PHY_MDIO, ETH_PHY_TYPE, ETH_CLK_MODE)) {
        Serial.println("[ETH] FEHLER: ETH.begin() fehlgeschlagen!");
        return false;
    }
    
    Serial.println("[ETH] ETH.begin() erfolgreich!");
    Serial.println("[ETH] Warte auf IP-Adresse (DHCP)...");
    
    int timeout = 20;
    while (!_ethConnected && timeout > 0) {
        delay(500);
        Serial.print(".");
        timeout--;
    }
    
    if (_ethConnected) {
        Serial.println("\n[ETH] ✓ Ethernet bereit");
        return true;
    }
    
    Serial.println("\n[ETH] ✗ Ethernet Timeout");
    return false;
}

bool NetworkManager::initEthernetStatic() {
    Serial.println("[ETH] Initialisiere Ethernet mit statischer IP...");
    Serial.println("[ETH] IP: " LOCAL_ETH_IP ", Gateway: " LOCAL_ETH_GATEWAY);
    
    // Delay vor ETH.begin()
    delay(2000);
    
    if (!ETH.begin(ETH_PHY_ADDR, ETH_PHY_POWER, ETH_PHY_MDC, 
                   ETH_PHY_MDIO, ETH_PHY_TYPE, ETH_CLK_MODE)) {
        Serial.println("[ETH] FEHLER: ETH.begin() fehlgeschlagen!");
        return false;
    }
    
    // Statische IP konfigurieren
    IPAddress ip, gateway, subnet, dns;
    ip.fromString(LOCAL_ETH_IP);
    gateway.fromString(LOCAL_ETH_GATEWAY);
    subnet.fromString(LOCAL_ETH_SUBNET);
    dns.fromString(LOCAL_ETH_DNS);
    
    ETH.config(ip, gateway, subnet, dns);
    
    Serial.println("[ETH] Warte auf Link...");
    int timeout = 20;
    while (!_ethConnected && timeout > 0) {
        delay(500);
        Serial.print(".");
        timeout--;
    }
    
    if (_ethConnected) {
        Serial.print("\n[ETH] ✓ Ethernet bereit: ");
        Serial.println(ETH.localIP());
        return true;
    }
    
    Serial.println("\n[ETH] ✗ Ethernet Timeout");
    return false;
}

bool NetworkManager::connectWiFi(const char* ssid, const char* password, int timeout) {
    Serial.print("[WiFi] Verbinde mit: ");
    Serial.println(ssid);
    
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < timeout * 2) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        _wifiConnected = true;
        _status = NetworkStatus::CONNECTED;
        Serial.println();
        Serial.print("[WiFi] ✓ Verbunden! IP: ");
        Serial.println(WiFi.localIP());
        Serial.print("[WiFi] Gateway:      ");
        Serial.println(WiFi.gatewayIP());
        Serial.print("[WiFi] RSSI:         ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");
        return true;
    }
    
    _wifiConnected = false;
    _status = NetworkStatus::ERROR;
    Serial.println();
    Serial.println("[WiFi] ✗ Verbindung fehlgeschlagen!");
    return false;
}

bool NetworkManager::isWiFiConnected() {
    _wifiConnected = (WiFi.status() == WL_CONNECTED);
    return _wifiConnected;
}

IPAddress NetworkManager::getWiFiIP() {
    return WiFi.localIP();
}

int NetworkManager::getWiFiRSSI() {
    return WiFi.RSSI();
}

bool NetworkManager::isEthernetConnected() {
    return _ethConnected;
}

IPAddress NetworkManager::getEthernetIP() {
    return ETH.localIP();
}

bool NetworkManager::hasInternetConnection() {
    return isWiFiConnected() || isEthernetConnected();
}

ConnectionType NetworkManager::getConnectionType() {
    if (_wifiConnected && _ethConnected) return ConnectionType::BOTH;
    if (_wifiConnected) return ConnectionType::WIFI;
    if (_ethConnected) return ConnectionType::ETHERNET;
    return ConnectionType::NONE;
}

void NetworkManager::handleWiFiReconnect() {
    if (!_wifiConnected && millis() - _lastReconnectAttempt > _reconnectInterval) {
        _lastReconnectAttempt = millis();
        Serial.println("[WiFi] Versuche Reconnect...");
        WiFi.reconnect();
    }
}

void NetworkManager::loop() {
    // WiFi-Status überwachen
    bool currentWiFiStatus = (WiFi.status() == WL_CONNECTED);
    
    if (_wifiConnected && !currentWiFiStatus) {
        Serial.println("[WiFi] Verbindung verloren!");
        _wifiConnected = false;
    }
    
    // Automatischer Reconnect
    handleWiFiReconnect();
}

void NetworkManager::reconnect() {
    Serial.println("[NET] Erzwinge Reconnect...");
    
    if (!isWiFiConnected()) {
        connectWiFi(WIFI_SSID, WIFI_PASSWORD);
    }
}

void NetworkManager::printNetworkInfo() {
    Serial.println("\n┌─── Netzwerk-Status ───────────────────┐");
    
    Serial.print("│ WiFi:         ");
    if (isWiFiConnected()) {
        Serial.print(getWiFiIP());
        Serial.print(" (");
        Serial.print(getWiFiRSSI());
        Serial.println(" dBm)");
    } else {
        Serial.println("Nicht verbunden");
    }
    
    Serial.print("│ Ethernet:     ");
    if (isEthernetConnected()) {
        Serial.println(getEthernetIP());
    } else {
        Serial.println("Nicht verbunden");
    }
    
    Serial.print("│ Internet:     ");
    Serial.println(hasInternetConnection() ? "Verfügbar ✓" : "Nicht verfügbar ✗");
    
    Serial.println("└────────────────────────────────────────┘");
}