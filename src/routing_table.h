#ifndef ROUTING_TABLE_H
#define ROUTING_TABLE_H

#include <Arduino.h>
#include <IPAddress.h>

// ╔════════════════════════════════════════════════════════════════╗
// ║  Routing Table für ESP32-EVB Gateway                           ║
// ║  Verwaltet statische Routen für VPN-Traffic                    ║
// ╚════════════════════════════════════════════════════════════════╝

#define MAX_ROUTES 10

struct RouteEntry {
    IPAddress destination;
    IPAddress netmask;
    IPAddress gateway;
    bool active;
    char description[32];
};

class RoutingTable {
public:
    RoutingTable();
    
    // Route hinzufügen/entfernen
    bool addRoute(IPAddress destination, IPAddress netmask, IPAddress gateway, const char* desc = "");
    bool removeRoute(IPAddress destination);
    void clearAll();
    
    // Route suchen
    IPAddress findGateway(IPAddress destination);
    bool hasRoute(IPAddress destination);
    
    // Status
    int getRouteCount();
    void printTable();
    
private:
    RouteEntry _routes[MAX_ROUTES];
    int _routeCount;
    
    bool matchesNetwork(IPAddress ip, IPAddress network, IPAddress mask);
};

#endif // ROUTING_TABLE_H