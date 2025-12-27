<<<<<<< HEAD
﻿# ESP32-EVB WireGuard VPN Gateway

🔒 **Sichere Remote-Programmierung für CODESYS SPS über WireGuard VPN**

Dieses Projekt ermöglicht den sicheren Fernzugriff auf CODESYS-basierte SPS-Steuerungen über einen verschlüsselten WireGuard VPN-Tunnel. Das ESP32-EVB fungiert als Edge-Gateway zwischen dem lokalen Maschinennetzwerk und dem Internet.

## 🎯 Use Case

```
┌─────────────────┐     VPN Tunnel      ┌─────────────────┐     Ethernet     ┌─────────────┐
│  Entwickler-PC  │◄──────────────────►│    ESP32-EVB    │◄────────────────►│ CODESYS SPS │
│  (irgendwo)     │   10.252.1.0/24   │   VPN Gateway   │   10.0.0.0/24    │  10.0.0.1   │
└─────────────────┘                     └─────────────────┘                  └─────────────┘
        │                                       │
        │                                       │
        ▼                                       ▼
   CODESYS IDE                            LTE/5G Router
   Remote-Zugriff                         Mobilfunknetz
```

## ✨ Features

- **WireGuard VPN** - State-of-the-art Verschlüsselung (ChaCha20-Poly1305)
- **CODESYS Bridge** - Transparentes Forwarding von Gateway (1217) und Runtime (11740) Ports
- **Dual-Stack Netzwerk** - WiFi für VPN, Ethernet für SPS-Netzwerk
- **Zero-Config SPS** - Keine Änderungen an der SPS-Konfiguration nötig
- **Minimale Angriffsfläche** - Kein Webserver, kein SSH, keine Shell

---

## 🔐 Sicherheit: ESP32 vs Linux Gateway

### Warum ESP32 statt Raspberry Pi / Linux?

| Aspekt | ESP32 Gateway | Linux Gateway (RPi) |
|--------|---------------|---------------------|
| **Angriffsfläche** | ~300KB Firmware, nur WireGuard | 1000+ Pakete, SSH, systemd, etc. |
| **Shell-Zugang** | ❌ Nicht vorhanden | ⚠️ SSH standardmäßig aktiv |
| **Remote Exploits** | ❌ Kein Netzwerk-Stack außer WG | ⚠️ SSH, HTTP, viele Dienste |
| **Privilege Escalation** | ❌ Kein Betriebssystem | ⚠️ Linux Kernel + Userspace |
| **Update-Zwang** | Firmware = Funktion | Ständige Security-Patches nötig |
| **Boot-Zeit** | < 5 Sekunden | 30-60 Sekunden |
| **Stromverbrauch** | ~0.5W | ~3-5W |
| **Kosten** | ~20€ | ~50-80€ |

### Security by Design

```
┌────────────────────────────────────────────────────────────────┐
│                    ANGRIFFSFLÄCHEN-VERGLEICH                   │
├────────────────────────────────────────────────────────────────┤
│                                                                │
│  Linux Gateway:                                                │
│  ┌─────────────────────────────────────────────────────────┐  │
│  │ SSH │ HTTP │ FTP │ Telnet │ NTP │ DNS │ SNMP │ ... │ WG │  │
│  └─────────────────────────────────────────────────────────┘  │
│       ↑     ↑     ↑      ↑      ↑     ↑     ↑           ↑     │
│       └─────┴─────┴──────┴──────┴─────┴─────┘           │     │
│                    ANGRIFFSVEKTOREN              NUR DIESER   │
│                                                  IST NÖTIG    │
│                                                                │
│  ESP32 Gateway:                                                │
│  ┌─────────────────────────────────────────────────────────┐  │
│  │                         WireGuard                       │  │
│  └─────────────────────────────────────────────────────────┘  │
│                              ↑                                 │
│                    EINZIGER EINSTIEGSPUNKT                    │
│                                                                │
└────────────────────────────────────────────────────────────────┘
```

### Kryptografie

- **VPN-Verschlüsselung**: ChaCha20-Poly1305 (AEAD)
- **Schlüsselaustausch**: Curve25519 (ECDH)
- **Authentifizierung**: Ed25519 Signaturen
- **Perfect Forward Secrecy**: Ja (Sitzungsschlüssel)
- **Post-Quantum**: Migration zu Kyber768 möglich

### Was ESP32 NICHT hat (= weniger Angriffsfläche)

| Nicht vorhanden | Konsequenz |
|-----------------|------------|
| Kein SSH-Server | Kein Brute-Force auf Passwörter möglich |
| Kein Webserver | Keine Web-Exploits (XSS, CSRF, RCE) |
| Keine Shell | Keine Command Injection |
| Kein Paketmanager | Keine Supply-Chain-Attacks |
| Kein Dateisystem | Keine Malware-Persistenz |
| Keine Benutzerverwaltung | Keine Privilege Escalation |

---

## 📦 Hardware

- **Board**: [Olimex ESP32-EVB-IND](https://www.olimex.com/Products/IoT/ESP32/ESP32-EVB/) (Industrieversion -40°C bis +85°C)
- **Ethernet PHY**: LAN8710A (100 Mbit/s)
- **WiFi**: 2.4 GHz für VPN-Uplink
- **Stromversorgung**: 5-12V DC

## 🚀 Schnellstart

### 1. Repository klonen
```bash
git clone https://github.com/behindvillager/eq-esp32EVB.git
cd eq-esp32EVB
```

### 2. Credentials konfigurieren
```bash
cp src/credentials.h.example src/credentials.h
# Editieren und Zugangsdaten eintragen
```

### 3. WireGuard Keys generieren
```bash
# Auf dem Cloud-Server:
wg genkey | tee privatekey | wg pubkey > publickey
```

### 4. Build & Upload
```bash
pio run --target upload
pio device monitor
```

## 📁 Projektstruktur

```
esp32evb-wireguard-gateway/
├── src/
│   ├── main.cpp              # Einstiegspunkt
│   ├── wireguard_config.*    # WireGuard-Konfiguration
│   ├── network_manager.*     # WiFi + Ethernet Management
│   ├── codesys_bridge.*      # TCP-Proxy für CODESYS
│   ├── routing_table.*       # Routing-Entscheidungen
│   ├── credentials.h         # 🔒 NICHT in Git!
│   └── credentials.h.example # Template für Credentials
├── include/
│   └── pin_definitions.h     # GPIO-Definitionen
├── docs/
│   ├── network_architecture.md
│   └── wireguard_setup.md
├── scripts/
│   ├── generate_keys.sh
│   └── cloud_wg_config.conf
├── platformio.ini
└── README.md
```

## 🔧 Konfiguration

### WiFi (VPN-Uplink)
Das ESP32 verbindet sich per WiFi mit dem LTE-Router:
```cpp
#define WIFI_SSID     "MeinLTERouter"
#define WIFI_PASSWORD "SuperGeheim123"
```

### Ethernet (SPS-Netzwerk)
Statische IP im Maschinennetzwerk:
```cpp
#define LOCAL_ETH_IP      "10.0.0.3"
#define LOCAL_ETH_GATEWAY "10.0.0.1"  // Oft die SPS
```

### WireGuard VPN
```cpp
#define WG_LOCAL_IP        "10.252.1.20"     // VPN-IP des ESP32
#define WG_ENDPOINT_HOST   "vpn.example.com" // Cloud-Server
#define WG_ENDPOINT_PORT   51820
```

---

## ✅ Produktions-Checkliste

- [ ] credentials.h mit echten Werten gefüllt
- [ ] WireGuard-Keys generiert und getauscht
- [ ] Cloud-Server WireGuard konfiguriert
- [ ] Firewall: Nur Port 51820/UDP offen
- [ ] SPS-Netzwerk isoliert (kein Internet-Zugang)
- [ ] LTE-Router mit statischer IP oder DynDNS
- [ ] Watchdog aktiviert (automatischer Neustart)
- [ ] Serieller Monitor nur für Debugging (später deaktivieren)

---

## 📜 Lizenz

MIT License - Siehe [LICENSE](LICENSE) für Details.

---

## 🤝 Contributing

Pull Requests willkommen! Bitte Issues für Bugs oder Feature-Requests öffnen.

## ⚠️ Haftungsausschluss

Diese Software wird "as is" bereitgestellt. Die Verwendung in produktiven Industrieumgebungen erfolgt auf eigene Verantwortung. Für kritische Infrastruktur sollten zusätzliche Sicherheitsmaßnahmen implementiert werden.
=======
# eq-esp32EVB

ESP32-Projekt für das Olimex ESP32-EVB Development Board.

## Hardware

- **Board:** Olimex ESP32-EVB
- **Mikrocontroller:** ESP32-WROOM-32
- **Features:**
  - 2x Relays (GPIO32, GPIO33)
  - 1x Button (GPIO34)
  - Ethernet (LAN8710A)
  - CAN Bus (GPIO5 TX, GPIO35 RX)
  - SD Card Slot
  - UEXT Connector (I2C, SPI, UART)
  - USB-OTG

## Entwicklungsumgebung

Dieses Projekt verwendet PlatformIO mit dem Arduino Framework.

### Voraussetzungen

- Visual Studio Code
- PlatformIO Extension

### Installation

1. Repository klonen
2. In VS Code öffnen
3. PlatformIO wird automatisch die Dependencies installieren

### Build & Upload

- **Build:** `PlatformIO: Build` (Ctrl+Alt+B)
- **Upload:** `PlatformIO: Upload` (Ctrl+Alt+U)
- **Serial Monitor:** `PlatformIO: Serial Monitor` (Ctrl+Alt+S)

## GPIO Pinout

| Funktion | GPIO |
|----------|------|
| Relay 1  | 32   |
| Relay 2  | 33   |
| Button   | 34   |
| CAN TX   | 5    |
| CAN RX   | 35   |
| I2C SDA  | 13   |
| I2C SCL  | 16   |

## Lizenz

TBD

## Autor

BEHINDVILLAGER
>>>>>>> 675bfc3 (Initial commit: ESP32-EVB project setup)
