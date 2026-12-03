<div align="center">

# 🎥 ESP32 OBS Tally Light

**Wireless, compact, and cool-running Tally Light for OBS Studio (WebSocket v5)**

[![Platform](https://img.shields.io/badge/Platform-ESP32-blue.svg?style=for-the-badge&logo=espressif)](https://www.espressif.com/)
[![OBS](https://img.shields.io/badge/OBS%20WebSocket-v5-302E31.svg?style=for-the-badge&logo=obsstudio)](https://obsproject.com/)
[![Arduino](https://img.shields.io/badge/Framework-Arduino-00979D.svg?style=for-the-badge&logo=arduino)](https://www.arduino.cc/)
[![License](https://img.shields.io/badge/License-MIT-green.svg?style=for-the-badge)](#license)

[English](README.md) | [Русский](README.ru.md)

</div>

---

## ✨ Features

* **Full OBS WebSocket v5 Support:** Native integration with modern OBS Studio (`op` codes, events, and requests).
* **Studio Mode Ready:** Accurately distinguishes between **Program (On Air)** and **Preview**, including automatic preview verification right after `SceneTransitionEnded`.
* **Built-in Web Configuration UI:** Change the OBS PC IP address, WebSocket port, and target scene name directly from your phone or PC browser—settings are saved to non-volatile memory (`Preferences`).
* **Thermal Optimization:** Runs CPU at `80 MHz` with `WIFI_PS_MIN_MODEM` power saving so compact boards (like ESP32 SuperMini) stay cool during long streams.
* **Dedicated Status LED:** Smooth PWM "breathing" effect on the bottom LED to confirm the device is alive and running.

---

## 🚦 LED Status Guide

The hardware uses **two upper RGB channels** for Tally status and **one lower Blue channel** for system status.

### Upper Tally LEDs
| Color | State | Meaning |
| :--- | :--- | :--- |
| 🔴 **Red** | On Air (Program) | Target scene is currently live in Program. |
| 🟢 **Green** | Preview | Target scene is queued in Preview (Studio Mode). |
| 🟡 **Yellow** | Waiting / Disconnected | Wi-Fi is connected, waiting for OBS Studio WebSocket connection. |
| ⚫ **Off** | Idle / Connecting | Searching for Wi-Fi, or connected to OBS while another scene is active. |

### Lower Status LED
| Color | Effect | Meaning |
| :--- | :--- | :--- |
| 🔵 **Blue** | Solid | Connecting to the Wi-Fi network. |
| 🔵 **Blue** | Smooth Breathing | Wi-Fi connected, normal loop operation. |

---

## 🛠 Hardware & Wiring

### Components
* **Microcontroller:** ESP32 (e.g., ESP32-C3 SuperMini or standard ESP32 dev board)
* **LED Modules:** 3× **HW-479** RGB LED modules (or common-cathode RGB LEDs with current-limiting resistors)
  * 2× modules wired in parallel for the upper **Tally** indicator (Red + Green channels)
  * 1× module for the lower **Status** indicator (Blue channel)

### Pinout

| Signal | ESP32 Pin | HW-479 Pin | Function |
| :--- | :---: | :---: | :--- |
| `TALLY_R` | `GPIO 2` | `R` (Upper LEDs) | Red channel (On Air) |
| `TALLY_G` | `GPIO 3` | `G` (Upper LEDs) | Green channel (Preview) |
| `STATUS_B` | `GPIO 4` | `B` (Lower LED) | Blue channel (System Status) |
| `GND` | `GND` | `GND / -` | Common Ground |

---

## 📦 Libraries & Dependencies

Install the following libraries via the Arduino IDE Library Manager before compiling:

1. **[WebSockets](https://github.com/Links2004/arduinoWebSockets)** by Markus Sattler (`WebSocketsClient.h`)
2. **[ArduinoJson](https://arduinojson.org/)** v7+ by Benoit Blanchon (`ArduinoJson.h`)

Built-in ESP32 Core libraries used: `WiFi.h`, `WebServer.h`, `Preferences.h`.

---

## 🚀 Getting Started

### 1. Configure OBS Studio
1. Open OBS Studio and go to **Tools → WebSocket Server Settings**.
2. Check **Enable WebSocket server**.
3. Ensure **Server Port** is set to `4455` (default).
4. **Uncheck** *Enable Authentication* (this firmware connects without a password handshake).

### 2. Flash the Firmware
1. Clone this repository and open the `.ino` file in **Arduino IDE**.
2. Enter your 2.4 GHz Wi-Fi credentials at the top of the sketch:
   ```cpp
   const char* ssid     = "YOUR_WIFI_SSID";
   const char* password = "YOUR_WIFI_PASSWORD";
   ```
3. Select your ESP32 board and COM port, then click **Upload**.

### 3. Configure via Web Interface
1. Open the Serial Monitor (`115200` baud) or check your router's client list for the hostname **`Tally-Indicator`** to find the ESP32's IP address.
2. Open `http://<ESP32_IP_ADDRESS>` in any browser (smartphone or PC).
3. Set:
   * **IP Компьютера с OBS / OBS IP:** Local IP of the PC running OBS.
   * **Порт WebSocket OBS / Port:** `4455` (or your custom port).
   * **Имя сцены в OBS / Scene Name:** Exact name of the scene to monitor.
4. Click **Save & Reboot** — the settings are permanently stored in flash memory.

---

## 📄 License

This project is open-source and available under the [MIT License](LICENSE).
