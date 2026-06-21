# WordClock App (Flutter)

The Flutter app serves as the user interface for controlling the WordClock. It communicates with the ESP32-S3 firmware via HTTP/REST and offers modern, cross-platform control for Android, Windows, and Web.

## 📱 Overview

The app manages all aspects of the WordClock control:

- **Connection Management**: Configure Wi-Fi credentials, connection establishment and discovery
- **Visualization**: Adjust brightness and RGB colors
- **Automation**: Night mode with automatic on/off schedules
- **Time Functions**: Configure alarms and timers
- **Offline Mode**: Local timekeeping without an ESP time source
- **Notifications**: Android NotificationListener integration

## 🧩 Features in Detail

### Connection Establishment

The app attempts to locate the WordClock using several discovery candidates:

- `http://192.168.10.2` (AP Mode)
- `http://wordclock.local` (mDNS)
- `http://www.wordclock.local` (mDNS alternative)

The base URL is cached and rediscovered using a retry/backoff strategy in case of connection issues.

### Visualization

- **Brightness**: Global brightness of the LED matrix (0-255)
- **Colors**: RGB color values for the display
- Real-time updates via the API

### Night Mode

Automatic turning on and off of the WordClock based on configured time slots:

- **Turn-off Time**: Hour and minute for shutting down
- **Turn-on Time**: Hour and minute for turning on
- Activation/deactivation via the UI

### Alarm

- **Configuration**: Set hour and minute
- **Activation**: Toggle the alarm on and off
- **Reset**: Reset the alarm (user-triggered action only)
- Visual feedback in the UI

### Timer

- **Configuration**: Set hours, minutes, and seconds
- **Control**: Start, cancel, and reset
- **Reset**: Reset the timer (user-triggered action only)
- Real-time countdown display

### Offline Mode

- **Local Time**: Run the clock without an ESP time source
- **Manual Input**: Set hour, minute, and second
- **Fallback**: Used in case of connection issues

### Notifications (Android)

- **NotificationListener**: Integration with the Android notification system
- **Display**: Visual representation of notifications on the WordClock
- **Platform-dependent**: Available on Android only

## 📂 Project Structure

```text
lib/
├── main.dart                     # App entry point, global state, card integration
├── cards/
│   ├── card_connections.dart     # Connection configuration and discovery
│   ├── card_visualisation.dart   # Brightness and colors
│   ├── card_automation.dart      # Night mode
│   ├── card_alarm.dart           # Alarm configuration
│   ├── card_timer.dart           # Timer configuration
│   ├── card_offline_mode.dart    # Offline mode
│   └── card_notification.dart    # Notifications (Android)
├── services/
│   └── esp_api.dart              # HTTP communication + discovery
└── ...
esp/
└── wordclock_web.html            # Web UI for ESP (standalone)
```

## ⚙️ Prerequisites

- Flutter SDK (matching `sdk: ^3.7.2`)
- Android Studio / Android SDK (for Android builds)
- Windows Build Tools + Visual Studio (for Windows EXE)
- Optional: Chrome/Edge for web testing

## 🚀 Local Development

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

## 🔌 ESP Communication

The app utilizes HTTP requests via `lib/services/esp_api.dart`.

### API Endpoints

- `GET /api/ping` - Reachability check
- `GET /api/parameters` - Load current parameters
- `POST /api/parameters` - Update parameters
- `OPTIONS /api/parameters` - CORS Preflight

### Discovery Strategy

The app tries several candidates in the following order:
1. Saved base URL (if available)
2. `http://wordclock.local`
3. `http://www.wordclock.local`
4. `http://192.168.10.2` (AP Fallback)

## 🧠 Important Logic Notes

- **Alarm/Timer**: The UI shifts to "finished" once the target is reached automatically
- **Reset POSTs**: Should only be triggered by user action (button click), never automatically upon expiration/reach
- **Connection Caching**: The base URL is cached for better performance
- **Retry Mechanism**: Automatically retries with backoff in case of connection issues

## 🧪 Quality Assurance

```bash
flutter analyze
flutter test
```

## 🔗 Links

* Main documentation: [README](../README.md)
* Firmware documentation: [firmware README](../firmware/README.md)
* Project documentation: [docs README](../docs/README.md)