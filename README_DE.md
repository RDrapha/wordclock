# 🕒 ESP32-S3 WordClock

Ein vernetztes WordClock-System auf Basis eines ESP32-S3-Mikrocontrollers mit REST-Schnittstelle, WLAN-Anbindung, persistenter Konfigurationsspeicherung und Echtzeit-Steuerung einer WS2812B-LED-Matrix.

![Projektübersicht](docs/other/poster.png)

Dieses Projekt wurde im Rahmen des Bachelorstudiengangs Elektro- und Informationstechnik an der Technischen Hochschule Würzburg-Schweinfurt (THWS) entwickelt.

Mein Beitrag konzentrierte sich auf die Entwicklung der Embedded-Firmware für den ESP32-S3, einschließlich Netzwerkkommunikation, Zeitsynchronisation, REST-API-Implementierung, persistenter Konfigurationsspeicherung sowie der Ansteuerung einer WS2812B-LED-Matrix.

---

## 📑 Inhaltsverzeichnis

* [Projektübersicht](#-projektübersicht)
* [Verwendete Technologien](#️-verwendete-technologien)
* [Systemarchitektur](#-systemarchitektur)
* [Repository-Struktur](#-repository-struktur)
* [Funktionsumfang](#-funktionsumfang)
* [Mein Beitrag](#-mein-beitrag)
* [Schnellstart](#-schnellstart)
* [Dokumentation](#-dokumentation)

---

## ✨ Projektübersicht

Ziel des Projekts war die Entwicklung einer modernen, netzwerkfähigen WordClock, die sowohl im Online- als auch im Offline-Betrieb zuverlässig funktioniert.

Schwerpunkte:

* Embedded-Firmwareentwicklung für den ESP32-S3
* Plattformübergreifende Anwendung zur Konfiguration und Steuerung
* REST-basierte Kommunikation zwischen Gerät und Anwendung
* Zuverlässige Online- und Offline-Zeitverwaltung
* Persistente Speicherung von Konfigurationsparametern
* Echtzeit-Steuerung einer LED-Matrix
* Erweiterbare Softwarearchitektur für zukünftige Funktionen

---

## 🛠️ Verwendete Technologien

### Firmware

* ESP32-S3
* C++
* PlatformIO
* Arduino Framework
* WLAN
* HTTP / REST API
* mDNS
* NTP
* EEPROM
* WS2812B LEDs

### Anwendung

* Flutter
* Dart
* HTTP-Client

---

## 🧱 Systemarchitektur

```text
Flutter-Anwendung
  └─ HTTP API-Aufrufe
       ├─ GET  /api/ping
       ├─ GET  /api/parameters
       └─ POST /api/parameters

ESP32-S3 Firmware
  ├─ REST API + Webserver
  ├─ WLAN STA/AP + mDNS (wordclock.local)
  ├─ NTP-/Offline-Zeitlogik
  └─ WS2812B LED-Matrix-Steuerung
```

Die Anwendung kommuniziert über eine REST-basierte HTTP-Schnittstelle mit dem ESP32-S3. Konfigurationsparameter können gelesen und geändert werden, während die Firmware diese dauerhaft speichert und in Echtzeit auf die LED-Matrix anwendet.

---

## 📂 Repository-Struktur

```text
app/         Flutter-Anwendung (UI und Gerätesteuerung)
firmware/    ESP32-S3-Firmware auf Basis von PlatformIO und Arduino
docs/        Dokumentation, Diagramme und Projektmaterialien
```

---

## 🧩 Funktionsumfang

### 📱 Anwendung

* Geräteverbindung und Konfiguration
* Helligkeits- und RGB-Farbsteuerung
* Nachtmodus mit Zeitplanung
* Weckerverwaltung
* Timer-Konfiguration und Steuerung
* Offline-Modus
* Benachrichtigungsunterstützung

### 🔌 Firmware (ESP32-S3)

* REST-API-basierte Geräteschnittstelle
* WLAN-Station-Modus mit Access-Point-Fallback

  * SSID: `WordClock`
  * Passwort: `WordClock`
  * AP-IP: `192.168.10.2`
* mDNS-Unterstützung über `wordclock.local`
* Zeitsynchronisation via NTP mit Offline-Fallback
* WS2812B LED-Matrix-Steuerung
* Persistente Speicherung von Konfigurationsdaten
* Helligkeits- und Farbsteuerung
* Nachtmodus mit Zeitplanung
* Wecker- und Timerfunktion
* Betrieb ohne Internetverbindung

---

## 👨‍💻 Mein Beitrag

Mein Beitrag konzentrierte sich auf die Entwicklung der Embedded-Firmware für den ESP32-S3:

* Architektur und Implementierung der Firmware
* Entwicklung der REST-API
* WLAN-Kommunikation und Gerätekonfiguration
* Zeitsynchronisation und Offline-Zeitlogik
* Persistente Speicherung von Parametern
* Ansteuerung der WS2812B-LED-Matrix
* Systemintegration und Tests

---

## 🚀 Schnellstart

### Firmware kompilieren und flashen

```bash
cd firmware
pio run
pio run -t upload
```

---

## 📚 Dokumentation

* App-Dokumentation: [App README_DE](app/README_DE.md)
* Firmware-Dokumentation: [Firmware README_DE](firmware/README_DE.md)
* Projektdokumentation: [Docs README_DE](docs/README_DE.md)