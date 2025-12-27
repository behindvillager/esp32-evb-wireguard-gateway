# WireGuard VPN Setup Guide for ESP32-EVB Gateway

This document provides a step-by-step guide for setting up the WireGuard VPN on the ESP32-EVB and the cloud server, including configuration examples.

## Prerequisites

1. **ESP32-EVB Board**: Ensure you have the Olimex ESP32-EVB board.
2. **WireGuard Installed**: Install WireGuard on your cloud server. You can follow the installation instructions for your specific operating system.
3. **Network Access**: Ensure that your ESP32 can connect to the internet and that your cloud server is accessible.

## Step 1: Generate WireGuard Keys

Before configuring WireGuard, you need to generate a pair of private and public keys for both the ESP32 and the cloud server.

Run the following command on your cloud server:

```bash
wg genkey | tee privatekey | wg pubkey > publickey
```

Do the same on the ESP32 using the `generate_keys.sh` script provided in the `scripts` directory.

## Step 2: Configure the ESP32 WireGuard Settings

Edit the `src/wireguard_config.h` file to include your server's public key, endpoint, and the generated private key:

```cpp
#define WG_PRIVATE_KEY "your_esp32_private_key"
#define WG_PUBLIC_KEY "your_cloud_public_key"
#define WG_SERVER_ENDPOINT "your_cloud_server_ip:51820"
#define WG_ALLOWED_IPS "0.0.0.0/0" // Route all traffic through the VPN
```

## Step 3: Configure the Cloud Server WireGuard Settings

Edit the `scripts/cloud_wg_config.conf` file to set up the WireGuard configuration on your cloud server:

```
[Interface]
PrivateKey = your_cloud_private_key
Address = 10.0.0.1/24
ListenPort = 51820

[Peer]
PublicKey = your_esp32_public_key
AllowedIPs = 10.0.0.2/32
```

## Step 4: Start the WireGuard Tunnel on the ESP32

In your `src/main.cpp`, ensure that you initialize the WireGuard tunnel after connecting to WiFi:

```cpp
#include "wireguard_config.h"

// Inside setup()
if (startWireGuardTunnel()) {
    Serial.println("WireGuard tunnel established!");
} else {
    Serial.println("Failed to start WireGuard tunnel.");
}
```

## Step 5: Enable IP Forwarding on the Cloud Server

To allow traffic to be routed through the WireGuard tunnel, enable IP forwarding on your cloud server:

```bash
echo "net.ipv4.ip_forward=1" | sudo tee -a /etc/sysctl.conf
sudo sysctl -p
```

## Step 6: Configure Firewall Rules

Ensure that your firewall allows traffic on the WireGuard port (51820) and that it allows forwarding of packets between interfaces.

For example, using `iptables`:

```bash
sudo iptables -A INPUT -p udp --dport 51820 -j ACCEPT
sudo iptables -A FORWARD -i wg0 -j ACCEPT
sudo iptables -A FORWARD -o wg0 -j ACCEPT
```

## Step 7: Test the Connection

Once everything is configured, test the connection by pinging the cloud server from the ESP32:

```cpp
// Inside loop()
if (ping("10.0.0.1")) {
    Serial.println("Ping successful!");
} else {
    Serial.println("Ping failed.");
}
```

## Conclusion

You have successfully set up the ESP32-EVB as a WireGuard VPN gateway. This configuration allows you to securely route CODESYS data through a tunnel to your cloud server. Make sure to monitor the connection and adjust configurations as necessary for your specific use case.