# 🕒 ESP32-S3 WordClock

A network-connected WordClock system based on an ESP32-S3 microcontroller, featuring a REST-based control interface, Wi-Fi connectivity, persistent configuration storage, and real-time WS2812B LED matrix control.

![Project Overview](docs/other/poster.png)

This project was developed as part of the Bachelor's degree program in Electrical Engineering and Information Technology at the Technical University of Applied Sciences Würzburg-Schweinfurt (THWS).

My contribution focused on the development of the embedded firmware for the ESP32-S3, including network communication, time synchronization, REST API implementation, persistent configuration storage, and WS2812B LED matrix control.

---

## 📑 Table of Contents

* [Project Overview](#-project-overview)
* [Technologies](#️-technologies)
* [System Architecture](#-system-architecture)
* [Repository Structure](#-repository-structure)
* [Features](#-features)
* [My Contribution](#-my-contribution)
* [Quick Start](#-quick-start)
* [Documentation](#-documentation)

---

## ✨ Project Overview

The goal of this project was to develop a modern network-connected WordClock capable of operating reliably in both online and offline environments.

Key objectives:

* Embedded firmware development for ESP32-S3
* Cross-platform application for configuration and control
* REST-based communication between device and application
* Reliable online and offline timekeeping
* Persistent storage of configuration parameters
* Real-time LED matrix control
* Extensible architecture for future enhancements

---

## 🛠️ Technologies

### Firmware

* ESP32-S3
* C++
* PlatformIO
* Arduino Framework
* Wi-Fi
* HTTP / REST API
* mDNS
* NTP
* EEPROM
* WS2812B LEDs

### Application

* Flutter
* Dart
* HTTP client

---

## 🧱 System Architecture

```text
Flutter Application
  └─ HTTP API Calls
       ├─ GET  /api/ping
       ├─ GET  /api/parameters
       └─ POST /api/parameters

ESP32-S3 Firmware
  ├─ REST API + Web Server
  ├─ Wi-Fi STA/AP + mDNS (wordclock.local)
  ├─ NTP / Offline Timekeeping
  └─ WS2812B LED Matrix Control
```

The application communicates with the ESP32-S3 via a REST-based HTTP interface. Configuration parameters can be read and updated remotely, while the firmware stores relevant settings persistently and applies them to the LED matrix in real time.

---

## 📂 Repository Structure

```text
app/         Flutter application (UI and device control)
firmware/    ESP32-S3 firmware based on PlatformIO and Arduino
docs/        Documentation, diagrams, and project materials
```

---

## 🧩 Features

### 📱 Application

* Device connection and configuration
* Brightness and RGB color control
* Night mode scheduling
* Alarm management
* Timer configuration and control
* Offline mode support
* Notification support

### 🔌 Firmware (ESP32-S3)

* REST API-based control interface
* Wi-Fi station mode with access point fallback

  * SSID: `WordClock`
  * Password: `WordClock`
  * AP IP: `192.168.10.2`
* mDNS support via `wordclock.local`
* NTP synchronization with offline fallback
* WS2812B LED matrix control
* Persistent configuration storage
* Brightness and color control
* Night mode scheduling
* Alarm and timer functionality
* Offline operation without internet access

---

## 👨‍💻 My Contribution

My contribution focused on the development of the embedded firmware for the ESP32-S3:

* Firmware architecture and implementation
* REST API design and development
* Wi-Fi connectivity and device configuration
* Time synchronization and offline timekeeping logic
* Persistent parameter storage
* WS2812B LED matrix control
* System integration and testing

---

## 🚀 Quick Start

### Build and Flash Firmware

```bash
cd firmware
pio run
pio run -t upload
```

---

## 📚 Documentation

* Application documentation: [app README](app/README.md)
* Firmware documentation: [firmware README](firmware/README.md)
* Project documentation: [docs README](docs/README.md)