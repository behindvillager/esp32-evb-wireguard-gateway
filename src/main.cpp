#include <Arduino.h>
<<<<<<< HEAD
#include <WiFi.h>
#include <time.h>

#include "credentials.h"
#include "network_manager.h"
#include "wireguard_config.h"
#include "codesys_bridge.h"

// ╔════════════════════════════════════════════════════════════════╗
// ║  ESP32-EVB WireGuard VPN Gateway                               ║
// ║  für IFM CODESYS SPS Remote-Wartung                            ║
// ║                                                                ║
// ║  Hardware: Olimex ESP32-EVB-IND                                ║
// ║  Funktion: VPN-Tunnel zum Cloud-Server + SPS-Bridge            ║
// ╚════════════════════════════════════════════════════════════════╝

// === Pin Definitionen ===
#define RELAY1_PIN  32
#define RELAY2_PIN  33
#define BUTTON_PIN  34

// === Manager-Instanzen ===
NetworkManager networkManager;
WireGuardManager wireguard;
CodesysBridge codesysBridge;

// === Status-Variablen ===
bool systemReady = false;
unsigned long lastStatusPrint = 0;
const unsigned long STATUS_INTERVAL = 10000;  // Status alle 10 Sekunden (vorher 60)
unsigned long lastHeartbeat = 0;
const unsigned long HEARTBEAT_INTERVAL = 2000;  // Heartbeat alle 2 Sekunden

// === Relay-Blink für Status-Anzeige ===
void blinkRelay(int count, int delayMs = 200) {
    for (int i = 0; i < count; i++) {
        digitalWrite(RELAY1_PIN, HIGH);
        delay(delayMs);
        digitalWrite(RELAY1_PIN, LOW);
        delay(delayMs);
    }
}

// === VPN-Status über Relay 2 anzeigen ===
void updateVPNIndicator() {
    static unsigned long lastBlink = 0;
    static bool ledState = false;
    
    if (wireguard.isConnected()) {
        digitalWrite(RELAY2_PIN, HIGH);  // Dauerhaft an = VPN verbunden
    } else {
        // Blinken = VPN nicht verbunden
        if (millis() - lastBlink > 500) {
            lastBlink = millis();
            ledState = !ledState;
            digitalWrite(RELAY2_PIN, ledState);
        }
    }
}

// === Zeit synchronisieren ===
bool syncTime() {
    Serial.println("[TIME] Synchronisiere mit NTP-Server...");
    configTime(NTP_GMT_OFFSET, NTP_DAYLIGHT_OFFSET, NTP_SERVER);
    
    struct tm timeinfo;
    int retries = 0;
    while (!getLocalTime(&timeinfo) && retries < 15) {
        delay(1000);
        Serial.print(".");
        retries++;
    }
    
    if (retries < 15) {
        Serial.println();
        Serial.print("[TIME] ✓ Zeit synchronisiert: ");
        Serial.println(&timeinfo, "%d.%m.%Y %H:%M:%S");
        return true;
    }
    
    Serial.println();
    Serial.println("[TIME] ✗ Zeit-Sync fehlgeschlagen!");
    return false;
}

// === Gesamtstatus ausgeben ===
void printSystemStatus() {
    Serial.println("\n");
    Serial.println("╔══════════════════════════════════════════════════════════╗");
    Serial.println("║       ESP32-EVB VPN Gateway - System Status              ║");
    Serial.println("╚══════════════════════════════════════════════════════════╝");
    
    // Zeit
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
        Serial.print("Aktuelle Zeit: ");
        Serial.println(&timeinfo, "%d.%m.%Y %H:%M:%S");
    }
    
    // Einzelne Status-Blöcke
    networkManager.printNetworkInfo();
    wireguard.printStatus();
    codesysBridge.printStatus();
    
    // System-Info
    unsigned long uptime = millis() / 1000;
    Serial.println("\n┌─── System Info ────────────────────────┐");
    Serial.print("│ Uptime:       ");
    Serial.print(uptime / 3600);
    Serial.print("h ");
    Serial.print((uptime % 3600) / 60);
    Serial.print("m ");
    Serial.print(uptime % 60);
    Serial.println("s");
    Serial.print("│ Free Heap:    ");
    Serial.print(ESP.getFreeHeap() / 1024);
    Serial.println(" KB");
    Serial.print("│ System:       ");
    Serial.println(systemReady ? "BEREIT ✓" : "FEHLER ✗");
    Serial.println("└────────────────────────────────────────┘");
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("\n\n");
    Serial.println("╔══════════════════════════════════════════════════════════╗");
    Serial.println("║     ESP32-EVB WireGuard VPN Gateway                      ║");
    Serial.println("║     für IFM CODESYS SPS Remote-Wartung                   ║");
    Serial.println("║                                                          ║");
    Serial.println("║     Hardware: Olimex ESP32-EVB-IND                       ║");
    Serial.println("║     Version:  1.0.0                                      ║");
    Serial.println("╚══════════════════════════════════════════════════════════╝");
    Serial.println();
    
    // GPIO initialisieren
    pinMode(RELAY1_PIN, OUTPUT);
    pinMode(RELAY2_PIN, OUTPUT);
    pinMode(BUTTON_PIN, INPUT);
    
    digitalWrite(RELAY1_PIN, LOW);
    digitalWrite(RELAY2_PIN, LOW);
    
    // Start-Blink
    blinkRelay(2, 100);
    
    // ═══════════════════════════════════════════════════════════════
    // SCHRITT 1: Netzwerk initialisieren (WiFi + Ethernet Dual-Stack)
    // WiFi → Internet/VPN, Ethernet → lokale SPS
    // ═══════════════════════════════════════════════════════════════
    Serial.println("┌─────────────────────────────────────────┐");
    Serial.println("│ SCHRITT 1/4: Netzwerk (WiFi + Ethernet) │");
    Serial.println("└─────────────────────────────────────────┘");
    
    networkManager.begin();
    
    // WiFi für Internet/VPN-Verbindung
    Serial.println("[NET] Verbinde WiFi für VPN-Zugang...");
    if (!networkManager.connectWiFi(WIFI_SSID, WIFI_PASSWORD)) {
        Serial.println("\n[FATAL] WiFi-Verbindung fehlgeschlagen!");
        Serial.println("[FATAL] System wird in 10s neu gestartet...");
        delay(10000);
        ESP.restart();
    }
    Serial.println("[NET] ✓ WiFi verbunden!");
    
    // Ethernet für lokale SPS-Verbindung (statische IP)
    Serial.println("[NET] Initialisiere Ethernet für SPS...");
    if (!networkManager.initEthernetStatic()) {
        Serial.println("[WARN] Ethernet-Initialisierung fehlgeschlagen!");
        Serial.println("[WARN] SPS-Bridge wird nicht funktionieren!");
    } else {
        Serial.println("[NET] ✓ Ethernet initialisiert!");
    }
    
    blinkRelay(1);
    
    // ═══════════════════════════════════════════════════════════════
    // SCHRITT 2: Zeit synchronisieren (wichtig für WireGuard!)
    // ═══════════════════════════════════════════════════════════════
    Serial.println("\n┌─────────────────────────────────────────┐");
    Serial.println("│ SCHRITT 2/4: Zeit-Synchronisation       │");
    Serial.println("└─────────────────────────────────────────┘");
    
    if (!syncTime()) {
        Serial.println("[WARN] Zeit nicht synchronisiert!");
        Serial.println("[WARN] WireGuard Handshake könnte fehlschlagen!");
    }
    
    blinkRelay(1);
    
    // ═══════════════════════════════════════════════════════════════
    // SCHRITT 3: WireGuard VPN-Tunnel aufbauen
    // ═══════════════════════════════════════════════════════════════
    Serial.println("\n┌─────────────────────────────────────────┐");
    Serial.println("│ SCHRITT 3/4: WireGuard VPN              │");
    Serial.println("└─────────────────────────────────────────┘");
    
    if (wireguard.begin()) {
        wireguard.enableAutoReconnect(true);
        
        if (wireguard.connect()) {
            Serial.println("[VPN] ✓ WireGuard Tunnel AKTIV!");
            blinkRelay(2);
        } else {
            Serial.println("[VPN] ✗ WireGuard Verbindung fehlgeschlagen!");
            Serial.println("[VPN] System läuft ohne VPN weiter.");
            Serial.println("[VPN] Auto-Reconnect ist aktiviert.");
        }
    }
    
    // ═══════════════════════════════════════════════════════════════
    // SCHRITT 4: CODESYS Bridge starten
    // ═══════════════════════════════════════════════════════════════
    Serial.println("\n┌─────────────────────────────────────────┐");
    Serial.println("│ SCHRITT 4/4: CODESYS Bridge             │");
    Serial.println("└─────────────────────────────────────────┘");
    
    IPAddress spsIP;
    spsIP.fromString(SPS_IP_ADDRESS);
    
    // Dual-Port Bridge: 1217 (Gateway) + 11740 (Runtime)
    if (codesysBridge.begin(spsIP)) {
        codesysBridge.startListening();
        blinkRelay(1);
    }
    
    // ═══════════════════════════════════════════════════════════════
    // SETUP ABGESCHLOSSEN
    // ═══════════════════════════════════════════════════════════════
    systemReady = true;
    
    Serial.println("\n");
    Serial.println("╔══════════════════════════════════════════════════════════╗");
    Serial.println("║              SYSTEM BEREIT!                              ║");
    Serial.println("╚══════════════════════════════════════════════════════════╝");
    
    printSystemStatus();
    
    // Erfolgs-Blink: 3x schnell
    blinkRelay(3, 100);
    
    Serial.println("\n[SYSTEM] Gateway aktiv. Warte auf CODESYS-Verbindungen...");
    Serial.println("[TIPP] Button drücken für manuellen Status-Report.\n");
}

void loop() {
    // Netzwerk-Wartung
    networkManager.loop();
    
    // WireGuard-Wartung (inkl. Auto-Reconnect)
    wireguard.loop();
    
    // CODESYS Bridge - Daten weiterleiten
    codesysBridge.loop();
    
    // VPN-Status über Relay 2 anzeigen
    updateVPNIndicator();
    
    // Heartbeat: Kurze Lebenszeichen alle 2 Sekunden
    if (millis() - lastHeartbeat > HEARTBEAT_INTERVAL) {
        lastHeartbeat = millis();
        unsigned long uptime = millis() / 1000;
        Serial.print("[♥] ");
        Serial.print(uptime);
        Serial.print("s | ");
        if (networkManager.isEthernetConnected()) {
            Serial.print("ETH:OK");
        } else if (networkManager.isWiFiConnected()) {
            Serial.print("WiFi:OK");
        } else {
            Serial.print("NET:--");
        }
        Serial.print(" VPN:");
        Serial.print(wireguard.isConnected() ? "OK" : "--");
        Serial.print(" | Bridge:");
        Serial.print(codesysBridge.getActiveConnections());
        Serial.print(" | Heap:");
        Serial.print(ESP.getFreeHeap() / 1024);
        Serial.println("KB");
    }
    
    // Regelmäßiger Status-Report
    if (millis() - lastStatusPrint > STATUS_INTERVAL) {
        lastStatusPrint = millis();
        printSystemStatus();
    }
    
    // Button-Handler für manuellen Status
    static bool lastButtonState = HIGH;
    bool buttonState = digitalRead(BUTTON_PIN);
    
    if (lastButtonState == HIGH && buttonState == LOW) {
        Serial.println("\n[BUTTON] Manueller Status-Report...");
        printSystemStatus();
        
        // SPS-Verbindung testen (Runtime-Port)
        Serial.println("\n[TEST] Prüfe SPS-Erreichbarkeit...");
        if (codesysBridge.testSPSConnection(CODESYS_RUNTIME_PORT)) {
            Serial.println("[TEST] ✓ SPS erreichbar!");
            blinkRelay(2, 100);
        } else {
            Serial.println("[TEST] ✗ SPS nicht erreichbar!");
            blinkRelay(5, 50);
        }
    }
    lastButtonState = buttonState;
    
    // Kurze Pause
    delay(10);
}
=======

// Olimex ESP32-EVB Board
// GPIO Definitionen für das Olimex ESP32-EVB Board

// Relay
#define RELAY1 32
#define RELAY2 33

// Button
#define BUTTON 34

// I2C (für UEXT Connector)
#define I2C_SDA 13
#define I2C_SCL 16

// CAN (falls benötigt)
#define CAN_TX 5
#define CAN_RX 35

void setup() {
  // Serielle Kommunikation initialisieren
  Serial.begin(115200);
  Serial.println("Olimex ESP32-EVB Starting...");
  
  // GPIO für Relays als Output konfigurieren
  pinMode(RELAY1, OUTPUT);
  pinMode(RELAY2, OUTPUT);
  
  // GPIO für Button als Input konfigurieren
  pinMode(BUTTON, INPUT);
  
  // Relays initial ausschalten
  digitalWrite(RELAY1, LOW);
  digitalWrite(RELAY2, LOW);
  
  Serial.println("Setup complete!");
}

void loop() {
  // Haupt-Loop
  // Hier kommt Ihr Code hin
  
  delay(1000);
}
>>>>>>> 675bfc3 (Initial commit: ESP32-EVB project setup)
