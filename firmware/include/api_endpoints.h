
#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "state.h"
#include <DNSServer.h>

// Aus main.cpp:
extern WebServer Webserver;
extern Parameter_t Parameter;
extern bool NoWifi;          // aus main.cpp
extern DNSServer DnsServer;  // aus main.cpp
extern unsigned int aktstunde;   // laufende UTC-Zeit
extern unsigned int aktminute;
extern unsigned int aktsekunde;
extern unsigned long lastmillisSecond; // Basis für millis()-Zeitrechnung
extern volatile unsigned long parameterPostCounter; // zählt POST /api/parameters
extern volatile unsigned long ledChangePostCounter; // zählt POSTs mit Farb/Helligkeitsänderung
extern volatile unsigned long powerChangePostCounter; // zählt POSTs mit powerOn-Änderung
extern volatile unsigned long timerChangePostCounter; // zählt POSTs mit Timer-Änderungen
bool saveConfigData(); // in main.cpp deklariert
void resetConfigData(); // in main.cpp deklariert
void updateDisplayAfterConfigChange(); // in main.cpp implementiert

void registerApiRoutes();
void logInvalidRequest(); // Log-Funktion
void logUnknownRequest();

// — Implementierungsdetails in api_endpoints.cpp —
