# Network Architecture for ESP32-EVB WireGuard VPN Gateway

## Overview
This document outlines the network architecture for configuring the ESP32-EVB as a WireGuard VPN gateway. The architecture facilitates secure communication between the CODESYS system and a cloud server through a WireGuard tunnel.

## Components
1. **ESP32-EVB**: Acts as the VPN gateway, connecting to the local network and establishing a WireGuard tunnel to the cloud server.
2. **LTE Router**: Provides internet connectivity to the ESP32-EVB.
3. **CODESYS System**: The local automation system that communicates with the ESP32-EVB for data exchange.
4. **Cloud Server**: Hosts the WireGuard VPN server, receiving and routing data from the ESP32-EVB.

## Network Diagram
```
+------------------+       +------------------+
|   CODESYS System | <---- |    ESP32-EVB     |
|                  |       |  (WireGuard VPN) |
+------------------+       +------------------+
                                 |
                                 |
                                 |
                         +------------------+
                         |    LTE Router    |
                         +------------------+
                                 |
                                 |
                                 |
                         +------------------+
                         |   Cloud Server   |
                         |  (WireGuard VPN) |
                         +------------------+
```

## Data Flow
1. **CODESYS to ESP32-EVB**: The CODESYS system sends data to the ESP32-EVB over the local network.
2. **ESP32-EVB to Cloud Server**: The ESP32-EVB encapsulates the data in a WireGuard packet and sends it through the established VPN tunnel to the cloud server.
3. **Cloud Server to ESP32-EVB**: The cloud server processes incoming data and routes it back to the ESP32-EVB through the VPN tunnel.
4. **ESP32-EVB to CODESYS**: The ESP32-EVB receives the data from the cloud server and forwards it to the CODESYS system.

## Routing Setup
- The ESP32-EVB will manage routing rules to ensure that packets are directed to the correct destination based on their source and destination IP addresses.
- The routing table will be configured to handle both incoming and outgoing traffic, ensuring seamless communication between the CODESYS system and the cloud server.

## Security Considerations
- Ensure that the WireGuard keys are securely generated and stored.
- Regularly update the WireGuard configuration to maintain security and performance.
- Monitor the network traffic for any unauthorized access attempts.

## Conclusion
This network architecture provides a robust framework for utilizing the ESP32-EVB as a WireGuard VPN gateway, enabling secure and efficient communication between local automation systems and cloud services.