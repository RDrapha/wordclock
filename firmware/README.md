# WordClock Firmware (ESP32-S3)

The ESP32-S3 firmware is the core of the WordClock. It controls the LED matrix, provides a web interface for configuration, exposes a REST API for the Flutter app, and manages the time logic, including offline mode.

## 🔌 Overview

The firmware offers the following functionalities:

- **Web Interface**: HTML-based configuration UI
- **REST API**: HTTP/REST interface for the Flutter app
- **Wi-Fi Management**: Station mode with AP fallback
- **Time Logic**: NTP synchronization with offline fallback
- **LED Control**: WS2812B LED matrix with 117 LEDs
- **Persistence**: EEPROM storage for configurations
- **Automation**: Night mode, alarm, timer, and notifications

## 🧩 Features in Detail

### Web Interface

The built-in web interface allows configuration without using the app:

- **Main Page** (`GET /`): Overview and control
- **Save** (`POST /save`): Save configuration (Wi-Fi, night mode, etc.)
- **Refresh** (`POST /refresh`): Update color values

### REST API

The API enables communication with the Flutter app:

- **Health Check**: `GET /api/ping` → Returns `pong`
- **Read Parameters**: `GET /api/parameters` → JSON representation of the current state
- **Set Parameters**: `POST /api/parameters` → Updates parameters
- **CORS**: `OPTIONS /api/parameters` → Browser preflight handling

The API accepts both current and legacy field names to ensure backward compatibility.

### Wi-Fi Management

The firmware supports two operating modes:

**Station Mode (STA)**:
- Connects to the saved Wi-Fi network
- Obtains an IP address via DHCP
- mDNS name: `wordclock.local`

**Access Point (AP)**:
- Activates automatically if no Wi-Fi credentials are saved
- SSID: `WordClock`
- Password: `WordClock`
- AP IP: `192.168.10.2`

### Time Logic

- **NTP Synchronization**: Automatic time acquisition via NTP servers
- **Offline Fallback**: Local timekeeping in case of network failure
- **Manual Time**: Can be set manually via the app or API

### LED Control

- **Hardware**: WS2812B LED array (117 LEDs)
- **Library**: Powered by the Adafruit NeoPixel library
- **Functions**: Clock text display, status LEDs for alarm/timer/notifications

### Persistence

- **Storage**: EEPROM for non-volatile configuration storage
- **Parameters**: All critical settings are saved automatically
- **Recovery**: Automatic state restoration on boot

## 📂 Project Structure

```text
firmware/
├── include/
│   ├── state.h                    # Central parameter data model
│   ├── api_endpoints.h            # API definitions
│   └── website_html.h             # Embedded web interface
├── src/
│   ├── main.cpp                   # Main program entry point
│   ├── api_endpoints.cpp          # API routes and parameter mapping
│   ├── wifi_manager.cpp           # Wi-Fi management
│   ├── time_manager.cpp           # Time logic (NTP/Offline)
│   └── led_controller.cpp         # LED control
└── platformio.ini                 # Build and board configuration
```

## ⚙️ Hardware

- **Microcontroller**: ESP32-S3 (current board: `esp32-s3-devkitc-1`)
- **LEDs**: WS2812B LED array (117 LEDs)
- **Power Supply**: 5V for LEDs and controller
- **Flash**: 16MB
- **PSRAM**: Enabled

**Important Notes**:
- Ensure proper ground routing for longer LED strips
- Provide a sufficient power reserve for the LED load
- Use a data-capable USB cable for flashing/uploading

## 🔧 Software Prerequisites

### Recommended: VS Code with PlatformIO Extension

1. Install Visual Studio Code
2. Install the PlatformIO extension
3. Open the project folder in VS Code

### Alternative: PlatformIO Core (CLI)

1. Install Python
2. Install PlatformIO: `pip install platformio`
3. Execute builds via the CLI

## 🏗️ Build Configuration

The configuration file is located at `platformio.ini`:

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

**Customizations**:
- `board`: Change this to match your specific ESP32-S3 board
- `upload_port`: Set your specific COM port (e.g., `upload_port = COM8`)
- `monitor_speed`: Baud rate configuration for the serial monitor

## 🚀 Quick Start

### 1. Open the Project

Open the project folder inside VS Code.

### 2. Build

**VS Code**: Run the PlatformIO: Build task

**CLI**:
```bash
cd firmware
pio run
```

### 3. Flash / Upload

**VS Code**: Run the PlatformIO: Upload task

**CLI**:
```bash
cd firmware
pio run -t upload
```

Optional COM port setting in `platformio.ini`:
```ini
upload_port = COM8
```

### 4. Serial Monitor

**VS Code**: PlatformIO: Serial Monitor

**CLI**:
```bash
cd firmware
pio device monitor -b 115200
```

## 📡 Wi-Fi Behavior in Detail

### Boot Sequence

1. Firmware loads saved Wi-Fi credentials from EEPROM
2. If credentials exist: Attempt connection in Station Mode
3. If no credentials exist or the connection fails: Start Access Point Mode
4. The mDNS service is initiated (`wordclock.local`)

### AP Mode

- SSID: `WordClock`
- Password: `WordClock`
- IP: `192.168.10.2`
- Purpose: Initial setup and fallback during connection failures

### Station Mode

- Connects to the configured Wi-Fi network
- Obtains an IP via DHCP
- The web interface can be accessed via the DHCP IP address
- mDNS name: `wordclock.local`

## 🔌 REST API in Detail

### Base Endpoints

- `GET /api/ping` → Health check, returns: `pong`
- `GET /api/parameters` → Returns the current parameter state as JSON
- `POST /api/parameters` → Updates parameters
- `OPTIONS /api/parameters` → CORS Preflight

### Key Parameter Fields

**General**:
- `powerOn`, `isConnected`, `LoginSaved`
- `ssid`, `password`

**Visualization**:
- `brightness` (0-255)
- `colorRed`, `colorGreen`, `colorBlue`

**Night Mode**:
- `EnableNightMode`
- `displayOffStunden`, `displayOffMinuten`
- `displayOnStunden`, `displayOnMinuten`

**Alarm**:
- `alarmEnable`
- `alarmTimeStunden`, `alarmTimeMinuten`

**Timer**:
- `timerEnable`
- `timerDurationStunden`, `timerDurationMinuten`, `timerDurationSekunden`

**Offline Mode**:
- `offlineMode`
- `aktstunde`, `aktminute`, `aktsekunde`

**Notifications**:
- `notificationEnable`
- `newNotification`

### Legacy Compatibility

The firmware additionally accepts legacy field names (e.g., `RGBValueRed`, `utcaktstunde`) to ensure backward compatibility with older client versions.

## 🧠 Logic Notes

- **Persistence**: Parameters are permanently stored in the EEPROM
- **Performance**: HTTP responses are sent early before time-consuming background steps run
- **Protection**: Alarm, timer, and notification domains are protected against accidental overwrites during full-payload POST requests
- **Reset Logic**: Resets should only be triggered by deliberate user actions

## 🧪 Quality Assurance

```bash
cd firmware
pio run
pio check  # Optional
```

## 🛠️ Troubleshooting

### Upload Fails

- Verify that the correct board is selected in `platformio.ini`
- Set the correct COM port
- Ensure you are using a data-capable USB cable

### Unstable LED Display

- Use a 5V power supply with adequate power headroom
- Ensure a clean, common ground routing
- Watch out for voltage drops across longer LED strips

### Wi-Fi Connection Issues

- Verify your Wi-Fi credentials
- Check the local signal strength
- Use the AP mode as a manual fallback option

## 🔗 Links

* Main documentation: [README](../README.md)
* App documentation: [app README](../app/README.md)
* Project documentation: [docs README](../docs/README.md)