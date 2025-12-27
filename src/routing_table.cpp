#include "routing_table.h"

// ╔════════════════════════════════════════════════════════════════╗
// ║  Routing Table Implementation                                  ║
// ╚════════════════════════════════════════════════════════════════╝

RoutingTable::RoutingTable() : _routeCount(0) {
    clearAll();
}

void RoutingTable::clearAll() {
    for (int i = 0; i < MAX_ROUTES; i++) {
        _routes[i].active = false;
        _routes[i].description[0] = '\0';
    }
    _routeCount = 0;
}

bool RoutingTable::addRoute(IPAddress destination, IPAddress netmask, IPAddress gateway, const char* desc) {
    // Prüfen ob Route schon existiert
    for (int i = 0; i < MAX_ROUTES; i++) {
        if (_routes[i].active && _routes[i].destination == destination) {
            // Route aktualisieren
            _routes[i].netmask = netmask;
            _routes[i].gateway = gateway;
            strncpy(_routes[i].description, desc, sizeof(_routes[i].description) - 1);
            Serial.print("[ROUTE] Route aktualisiert: ");
            Serial.println(destination);
            return true;
        }
    }
    
    // Freien Slot finden
    for (int i = 0; i < MAX_ROUTES; i++) {
        if (!_routes[i].active) {
            _routes[i].destination = destination;
            _routes[i].netmask = netmask;
            _routes[i].gateway = gateway;
            _routes[i].active = true;
            strncpy(_routes[i].description, desc, sizeof(_routes[i].description) - 1);
            _routeCount++;
            
            Serial.print("[ROUTE] Route hinzugefügt: ");
            Serial.print(destination);
            Serial.print("/");
            Serial.print(netmask);
            Serial.print(" via ");
            Serial.println(gateway);
            return true;
        }
    }
    
    Serial.println("[ROUTE] FEHLER: Keine freien Slots!");
    return false;
}

bool RoutingTable::removeRoute(IPAddress destination) {
    for (int i = 0; i < MAX_ROUTES; i++) {
        if (_routes[i].active && _routes[i].destination == destination) {
            _routes[i].active = false;
            _routeCount--;
            Serial.print("[ROUTE] Route entfernt: ");
            Serial.println(destination);
            return true;
        }
    }
    return false;
}

bool RoutingTable::matchesNetwork(IPAddress ip, IPAddress network, IPAddress mask) {
    for (int i = 0; i < 4; i++) {
        if ((ip[i] & mask[i]) != (network[i] & mask[i])) {
            return false;
        }
    }
    return true;
}

IPAddress RoutingTable::findGateway(IPAddress destination) {
    for (int i = 0; i < MAX_ROUTES; i++) {
        if (_routes[i].active) {
            if (matchesNetwork(destination, _routes[i].destination, _routes[i].netmask)) {
                return _routes[i].gateway;
            }
        }
    }
    return IPAddress(0, 0, 0, 0);
}

bool RoutingTable::hasRoute(IPAddress destination) {
    for (int i = 0; i < MAX_ROUTES; i++) {
        if (_routes[i].active) {
            if (matchesNetwork(destination, _routes[i].destination, _routes[i].netmask)) {
                return true;
            }
        }
    }
    return false;
}

int RoutingTable::getRouteCount() {
    return _routeCount;
}

void RoutingTable::printTable() {
    Serial.println("\n┌─── Routing Table ─────────────────────┐");
    Serial.print("│ Aktive Routen: ");
    Serial.println(_routeCount);
    
    if (_routeCount == 0) {
        Serial.println("│ (keine Routen konfiguriert)");
    } else {
        for (int i = 0; i < MAX_ROUTES; i++) {
            if (_routes[i].active) {
                Serial.print("│ ");
                Serial.print(_routes[i].destination);
                Serial.print("/");
                Serial.print(_routes[i].netmask);
                Serial.print(" -> ");
                Serial.print(_routes[i].gateway);
                if (_routes[i].description[0] != '\0') {
                    Serial.print(" (");
                    Serial.print(_routes[i].description);
                    Serial.print(")");
                }
                Serial.println();
            }
        }
    }
    Serial.println("└────────────────────────────────────────┘");
}