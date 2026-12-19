# 🏡 Making Your Home Smart

**BCA152 – Smart Home Project**

A smart home automation system developed using ESP32 microcontrollers and Bluetooth Mesh (BLE Mesh). The system automatically controls a light through an LDR sensor while also supporting manual control through a web-based dashboard and physical push button.

## 📌 Project Overview

The project consists of three ESP32 nodes that communicate through a shared BLE Mesh network:

- **Light Sensor Node** – Detects darkness and brightness using an LDR sensor.
- **Switch Node** – Controls the relay based on commands received from the Light Sensor Node, Gateway, or physical push button.
- **Gateway Node** – Connects the BLE Mesh network to a Wi-Fi-based web dashboard for manual control.

The system provides both automatic and manual control of a connected electrical load.

## 🏗️ System Architecture

| Node | Main Components | Function |
|---|---|---|
| Light Sensor | ESP32, LDR module, LED | Detects light conditions and sends control messages |
| Switch | ESP32, 5V relay, LED, push button | Controls the connected load |
| Gateway | ESP32, Wi-Fi, BLE Mesh | Hosts the web dashboard and sends commands |

### Communication

- **BLE Mesh:** Communication between the ESP32 nodes.
- **Wi-Fi:** Connects the Gateway to the local network.
- **HTTP:** Provides access to the Gateway web dashboard.

## ⚙️ Hardware Components

- ESP32 development boards
- LDR sensor module with digital output (DO)
- Single-channel 5V relay module
- LEDs
- Push button
- Resistors
- Jumper wires
- USB cables
- Arduino Uno or suitable 5V power supply for the relay

## 📍 Pin Configuration

### Light Sensor Node

| Component | ESP32 GPIO |
|---|---|
| LDR Digital Output (DO) | GPIO 27 |
| LED | GPIO 18 |

### Switch Node

| Component | ESP32 GPIO |
|---|---|
| Relay Signal | GPIO 26 |
| Push Button | GPIO 23 |
| External LED | GPIO 18 |

### Gateway Node

| Component | ESP32 GPIO |
|---|---|
| Optional LED | GPIO 19 |

## 🔄 How the System Works

### 1. Automatic Light Control

The Light Sensor Node monitors the surrounding light condition using the LDR module.

- When darkness is detected, the sensor sends an ON command.
- When brightness is detected, the sensor sends an OFF command.
- The Switch Node receives the command and controls the relay.
- The external LED follows the relay state.

### 2. Manual Web Control

The Gateway hosts a web-based dashboard called **Psyduck Home**.

Users connected to the same local Wi-Fi network can access the dashboard through the Gateway's IP address.

The dashboard provides:
- Turn ON button
- Turn OFF button
- Basic system information

### 3. Physical Button Control

The Switch Node also has a physical push button that allows users to manually toggle the relay.

## 🌐 Gateway Dashboard

**Psyduck Home** is the web interface used to control the smart home system.

Features:
- Simple and responsive interface
- ON/OFF relay controls
- Project information and node descriptions
- Wi-Fi and BLE Mesh integration

## 📁 Project Structure

```text
Making-Your-Home-Smart/
│
├── common/
│   ├── ble/
│   │   ├── app_blecommon.c
│   │   └── app_blecommon.h
│   │
│   └── led/
│       ├── app_ledattn.c
│       └── app_ledattn.h
│
├── gateway/
│   ├── src/
│   ├── CMakeLists.txt
│   ├── platformio.ini
│   └── partitions.csv
│
├── light_sensor/
│   ├── src/
│   ├── CMakeLists.txt
│   └── platformio.ini
│
├── switch/
│   ├── src/
│   ├── CMakeLists.txt
│   └── platformio.ini
│
├── .gitignore
└── README.md
```

## 🛠️ Software and Development Tools

- Visual Studio Code
- PlatformIO
- ESP-IDF
- C
- nRF Mesh mobile application
- Git and GitHub

## 🚀 Building and Uploading

Each node is maintained as a separate PlatformIO project.

Open the desired node folder in the VS Code terminal and execute:

```bash
pio run
```

To upload firmware to the connected ESP32:

```bash
pio run -t upload
```

Repeat the process for the desired node.

## 📱 BLE Mesh Configuration

The three ESP32 nodes belong to the same BLE Mesh network.

| Node | Unicast Address |
|---|---|
| Switch | `0x0005` |
| Gateway | `0x0006` |
| Light Sensor | `0x0007` |

The network is configured using the nRF Mesh mobile application. The nodes require the appropriate Application Key binding and publication/subscription configuration to communicate.

## ⚠️ Current Limitations

- The Gateway dashboard does not currently display the real-time ON/OFF status of the relay.
- Users can determine the relay state through the physical LED indicator or actual relay operation.
- The system requires the Gateway and mobile device to be connected to the same local Wi-Fi network for web access.

## 🔮 Future Improvements

- Real-time relay status synchronization on the Gateway dashboard.
- Additional environmental sensors.
- Mobile application integration.
- Expanded smart home automation features.

## 👩‍💻 Project Information

**Project:** Making Your Home Smart  
**Course:** BCA152  
**Platform:** ESP32  
**Communication:** Bluetooth Mesh and Wi-Fi

---

*Developed as an academic laboratory for BCA152.*
