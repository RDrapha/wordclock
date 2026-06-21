# WordClock Firmware (ESP32-S3)

Die ESP32-S3-Firmware ist das Herzstück der WordClock. Sie steuert die LED-Matrix, bietet eine Weboberfläche zur Konfiguration, stellt eine REST-API für die Flutter-App bereit und verwaltet die Zeitlogik inkl. Offline-Betrieb.

## 🔌 Übersicht

Die Firmware bietet folgende Funktionalitäten:

- **Weboberfläche**: HTML-basierte Konfigurationsoberfläche
- **REST-API**: HTTP/REST-Schnittstelle für die Flutter-App
- **WLAN-Management**: Station-Modus mit AP-Fallback
- **Zeitlogik**: NTP-Synchronisation mit Offline-Fallback
- **LED-Steuerung**: WS2812B-LED-Matrix mit 117 LEDs
- **Persistenz**: EEPROM-Speicherung für Konfigurationen
- **Automatisierung**: Nachtmodus, Alarm, Timer, Benachrichtigungen

## 🧩 Features im Detail

### Weboberfläche

Die eingebaute Weboberfläche ermöglicht die Konfiguration ohne App:

- **Hauptseite** (`GET /`): Übersicht und Steuerung
- **Speichern** (`POST /save`): Konfiguration speichern (WLAN, Nachtmodus, etc.)
- **Aktualisieren** (`POST /refresh`): Farbwerte aktualisieren

### REST-API

Die API ermöglicht die Kommunikation mit der Flutter-App:

- **Health-Check**: `GET /api/ping` → Antwort `pong`
- **Parameter lesen**: `GET /api/parameters` → JSON mit aktuellem Zustand
- **Parameter setzen**: `POST /api/parameters` → Parameter aktualisieren
- **CORS**: `OPTIONS /api/parameters` → Preflight für Browser

Die API akzeptiert sowohl aktuelle als auch Legacy-Feldnamen für Abwärtskompatibilität.

### WLAN-Management

Die Firmware unterstützt zwei Betriebsarten:

**Station-Modus (STA)**:
- Verbindet sich mit gespeichertem WLAN
- Erhält IP via DHCP
- mDNS-Name: `wordclock.local`

**Access Point (AP)**:
- Wird aktiviert, wenn keine WLAN-Daten gespeichert sind
- SSID: `WordClock`
- Passwort: `WordClock`
- AP-IP: `192.168.10.2`

### Zeitlogik

- **NTP-Synchronisation**: Automatische Zeiterfassung via NTP-Server
- **Offline-Fallback**: Lokale Zeitführung bei Netzwerkausfall
- **Manuelle Zeit**: Kann über App/API gesetzt werden

### LED-Steuerung

- **Hardware**: WS2812B LED-Array (117 LEDs)
- **Steuerung**: Adafruit NeoPixel Bibliothek
- **Funktionen**: Uhrtext-Anzeige, Status-LEDs für Alarm/Timer/Benachrichtigungen

### Persistenz

- **Speicher**: EEPROM für dauerhafte Konfiguration
- **Parameter**: Alle wichtigen Einstellungen werden gespeichert
- **Wiederherstellung**: Automatisches Laden beim Start

## 📂 Projektstruktur

```text
firmware/
├── include/
│   ├── state.h                    # Zentrales Parameter-Datenmodell
│   ├── api_endpoints.h            # API-Definitionen
│   └── website_html.h             # Eingebettete Weboberfläche
├── src/
│   ├── main.cpp                   # Hauptprogramm
│   ├── api_endpoints.cpp          # API-Routen und Parameter-Mapping
│   ├── wifi_manager.cpp           # WLAN-Management
│   ├── time_manager.cpp           # Zeitlogik (NTP/Offline)
│   └── led_controller.cpp         # LED-Steuerung
└── platformio.ini                 # Build- und Board-Konfiguration
```

## ⚙️ Hardware

- **Mikrocontroller**: ESP32-S3 (aktuell: `esp32-s3-devkitc-1`)
- **LEDs**: WS2812B LED-Array (117 LEDs)
- **Stromversorgung**: 5V für LEDs und Controller
- **Flash**: 16MB
- **PSRAM**: Enabled

**Wichtige Hinweise**:
- Bei längeren LED-Strips auf saubere Masseführung achten
- Ausreichende Stromreserve für LED-Last
- Datentransfer-fähiges USB-Kabel für Upload verwenden

## 🔧 Software-Voraussetzungen

### Empfohlen: VS Code mit PlatformIO Extension

1. Visual Studio Code installieren
2. PlatformIO Extension installieren
3. Projekt in VS Code öffnen

### Alternativ: PlatformIO Core (CLI)

1. Python installieren
2. PlatformIO installieren: `pip install platformio`
3. Build über CLI ausführen

## 🏗️ Build-Konfiguration

Die Konfiguration befindet sich in `platformio.ini`:

```ini
[env:esp32-s3-devkitc-1]
platform = espressif32
board = esp32-s3-devkitc-1
framework = arduino
monitor_speed = 115200
upload_speed = 921600
board_build.flash_size = 16MB
board_build.psram = enabled
lib_deps = Adafruit NeoPixel
```

**Anpassungen**:
- `board`: An dein ESP32-S3 Board anpassen
- `upload_port`: COM-Port setzen (z.B. `upload_port = COM8`)
- `monitor_speed`: Baudrate für seriellen Monitor

## 🚀 Schnellstart

### 1. Projekt öffnen

Projektordner in VS Code öffnen.

### 2. Bauen

**VS Code**: PlatformIO: Build Task ausführen

**CLI**:
```bash
cd firmware
pio run
```

### 3. Flashen

**VS Code**: PlatformIO: Upload Task ausführen

**CLI**:
```bash
cd firmware
pio run -t upload
```

Optional COM-Port in `platformio.ini` setzen:
```ini
upload_port = COM8
```

### 4. Seriellen Monitor

**VS Code**: PlatformIO: Serial Monitor

**CLI**:
```bash
cd firmware
pio device monitor -b 115200
```

## 📡 WLAN-Verhalten im Detail

### Startsequenz

1. Firmware lädt gespeicherte WLAN-Daten aus EEPROM
2. Wenn Daten vorhanden: Verbindungsversuch im Station-Modus
3. Wenn keine Daten oder Verbindung fehlschlägt: AP-Modus starten
4. mDNS-Dienst wird gestartet (`wordclock.local`)

### AP-Modus

- SSID: `WordClock`
- Passwort: `WordClock`
- IP: `192.168.10.2`
- Zweck: Ersteinrichtung und Fallback bei Verbindungsproblemen

### Station-Modus

- Verbindet sich mit konfiguriertem WLAN
- Erhält IP via DHCP
- Weboberfläche über DHCP-IP erreichbar
- mDNS-Name: `wordclock.local`

## 🔌 REST-API im Detail

### Basis-Endpunkte

- `GET /api/ping` → Health-Check, Antwort: `pong`
- `GET /api/parameters` → Liefert aktuellen Parameterzustand als JSON
- `POST /api/parameters` → Aktualisiert Parameter
- `OPTIONS /api/parameters` → CORS Preflight

### Wichtige Parameterfelder

**Allgemein**:
- `powerOn`, `isConnected`, `LoginSaved`
- `ssid`, `password`

**Visualisierung**:
- `brightness` (0-255)
- `colorRed`, `colorGreen`, `colorBlue`

**Nachtmodus**:
- `EnableNightMode`
- `displayOffStunden`, `displayOffMinuten`
- `displayOnStunden`, `displayOnMinuten`

**Alarm**:
- `alarmEnable`
- `alarmTimeStunden`, `alarmTimeMinuten`

**Timer**:
- `timerEnable`
- `timerDurationStunden`, `timerDurationMinuten`, `timerDurationSekunden`

**Offline-Modus**:
- `offlineMode`
- `aktstunde`, `aktminute`, `aktsekunde`

**Benachrichtigungen**:
- `notificationEnable`
- `newNotification`

### Legacy-Kompatibilität

Die Firmware akzeptiert zusätzlich Legacy-Feldnamen (z.B. `RGBValueRed`, `utcaktstunde`) für Abwärtskompatibilität mit älteren Clients.

## 🧠 Logik-Hinweise

- **Persistenz**: Parameter werden dauerhaft im EEPROM gespeichert
- **Performance**: HTTP-Antwort wird früh gesendet, bevor zeitintensive Schritte laufen
- **Schutz**: Alarm-, Timer- und Notification-Domaenen sind gegen unbeabsichtigtes Überschreiben bei Full-Payload-POSTs abgesichert
- **Reset-Logik**: Resets sollten nur durch Nutzeraktion ausgelöst werden

## 🧪 Qualitätssicherung

```bash
cd firmware
pio run
pio check  # Optional
```

## 🛠️ Typische Fehlerbilder

### Upload schlägt fehl

- Korrektes Board in `platformio.ini` prüfen
- Richtigen COM-Port setzen
- Datentransfer-fähiges USB-Kabel verwenden

### LED-Anzeige instabil

- 5V-Netzteil mit ausreichender Reserve verwenden
- Gemeinsame Masseführung sauber aufbauen
- Spannungsabfall bei längeren Strips beachten

### WLAN-Verbindungsprobleme

- WLAN-Credentials prüfen
- Signalstärke überprüfen
- AP-Modus als Fallback nutzen

## 🔗 Verweise

* Hauptdokumentation: [README_DE](../README_DE.md)
* App-Dokumentation: [App README_DE](../app/README_DE.md)
* Projektdokumentation: [Docs README_DE](../docs/README_DE.md)





