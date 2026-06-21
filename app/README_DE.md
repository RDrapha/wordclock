# WordClock App (Flutter)

Die Flutter-App ist die Benutzeroberfläche zur Steuerung der WordClock. Sie kommuniziert über HTTP/REST mit der ESP32-S3-Firmware und bietet eine moderne, plattformübergreifende Steuerungsmöglichkeit für Android, Windows und Web.

## 📱 Übersicht

Die App verwaltet alle Aspekte der WordClock-Steuerung:

- **Verbindungsverwaltung**: WLAN-Zugangsdaten konfigurieren, Verbindungsaufbau und Discovery
- **Visualisierung**: Helligkeit und RGB-Farben anpassen
- **Automatisierung**: Nachtmodus mit automatischen Ein-/Ausschaltzeiten
- **Zeitfunktionen**: Wecker und Timer konfigurieren
- **Offline-Betrieb**: Lokale Zeitführung ohne ESP-Zeitquelle
- **Benachrichtigungen**: Android NotificationListener-Integration

## 🧩 Features im Detail

### Verbindungsaufbau

Die App versucht, die WordClock über mehrere Discovery-Kandidaten zu finden:

- `http://192.168.10.2` (AP-Modus)
- `http://wordclock.local` (mDNS)
- `http://www.wordclock.local` (mDNS-Alternative)

Die Base-URL wird gecacht und bei Verbindungsproblemen mit Retry/Backoff neu ermittelt.

### Visualisierung

- **Helligkeit**: Globale Helligkeit der LED-Matrix (0-255)
- **Farben**: RGB-Farbwerte für die Anzeige
- Echtzeit-Updates über die API

### Nachtmodus

Automatisches Ein- und Ausschalten der WordClock basierend auf konfigurierten Zeitfenstern:

- **Ausschaltzeit**: Stunde und Minute für das Abschalten
- **Einschaltzeit**: Stunde und Minute für das Einschalten
- Aktivierung/Deaktivierung über UI

### Wecker

- **Konfiguration**: Stunde und Minute einstellen
- **Aktivierung**: Wecker ein- und ausschalten
- **Reset**: Wecker zurücksetzen (nur durch Nutzeraktion)
- Visuelle Rückmeldung in der UI

### Timer

- **Konfiguration**: Stunden, Minuten und Sekunden einstellen
- **Steuerung**: Starten, Abbrechen und Zurücksetzen
- **Reset**: Timer zurücksetzen (nur durch Nutzeraktion)
- Echtzeit-Countdown-Anzeige

### Offline-Modus

- **Lokale Zeit**: Uhrzeit ohne ESP-Zeitquelle betreiben
- **Manuelle Eingabe**: Stunde, Minute und Sekunde setzen
- **Fallback**: Nutzung bei Verbindungsproblemen

### Benachrichtigungen (Android)

- **NotificationListener**: Integration mit Android-Benachrichtigungssystem
- **Anzeige**: Visuelle Darstellung von Benachrichtigungen auf der WordClock
- **Plattformabhängig**: Nur auf Android verfügbar

## 📂 Projektstruktur

```text
lib/
├── main.dart                     # App-Start, globaler Zustand, Karten-Integration
├── cards/
│   ├── card_connections.dart     # Verbindungskonfiguration und Discovery
│   ├── card_visualisation.dart   # Helligkeit und Farben
│   ├── card_automation.dart      # Nachtmodus
│   ├── card_alarm.dart           # Wecker-Konfiguration
│   ├── card_timer.dart           # Timer-Konfiguration
│   ├── card_offline_mode.dart    # Offline-Modus
│   └── card_notification.dart    # Benachrichtigungen (Android)
├── services/
│   └── esp_api.dart              # HTTP-Kommunikation + Discovery
└── ...
esp/
└── wordclock_web.html            # Web-UI für ESP (separat)
```

## ⚙️ Voraussetzungen

- Flutter SDK (passend zu `sdk: ^3.7.2`)
- Android Studio / Android SDK (für Android-Builds)
- Windows Build Tools + Visual Studio (für Windows-EXE)
- Optional: Chrome/Edge für Web-Tests

## 🚀 Lokale Entwicklung

```bash
flutter clean
flutter pub get
flutter run
```

## 🏗️ Builds

### Android APK (Release)

```bash
flutter build apk --release
```

Output: `build/app/outputs/flutter-apk/app-release.apk`

### Web (Release)

```bash
flutter build web --release
```

Output: `build/web/`

### Windows EXE (Release)

```bash
flutter build windows --release
```

Output: `build/windows/x64/runner/Release/`

## 🔌 ESP-Kommunikation

Die App nutzt HTTP-Requests über `lib/services/esp_api.dart`.

### API-Endpunkte

- `GET /api/ping` - Erreichbarkeitstest
- `GET /api/parameters` - Aktuelle Parameter laden
- `POST /api/parameters` - Parameter aktualisieren
- `OPTIONS /api/parameters` - CORS Preflight

### Discovery-Strategie

Die App probiert mehrere Kandidaten in folgender Reihenfolge:
1. Gespeicherte Base-URL (falls vorhanden)
2. `http://wordclock.local`
3. `http://www.wordclock.local`
4. `http://192.168.10.2` (AP-Fallback)

## 🧠 Wichtige Logik-Hinweise

- **Wecker/Timer**: Bei automatisch erreichtem Ziel wird die UI auf "fertig" gesetzt
- **Reset-POSTs**: Sollen nur durch Nutzeraktion (Button) ausgelöst werden, nicht automatisch beim Erreichen/Ablauf
- **Connection-Caching**: Die Base-URL wird für Performance gecacht
- **Retry-Mechanismus**: Bei Verbindungsproblemen wird mit Backoff neu versucht

## 🧪 Qualitätssicherung

```bash
flutter analyze
flutter test
```
## 🔗 Verweise

* Hauptdokumentation: [README_DE](../README_DE.md)
* Firmware-Dokumentation: [Firmware README_DE](../firmware/README_DE.md)
* Projektdokumentation: [Docs README_DE](../docs/README_DE.md)



