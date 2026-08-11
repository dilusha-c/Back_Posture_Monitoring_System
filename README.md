# Back Posture Monitoring System

An ESP32-based back-posture monitor. Three MPU6050 motion sensors measure the upper, middle, and lower back. The ESP32 classifies the posture, sends readings to a local Node.js server, and the browser dashboard displays live data and can start calibration.

## How it works

```text
MPU6050 x3 -> TCA9548A I2C multiplexer -> ESP32 -> HTTP -> Node.js server -> Socket.IO -> browser dashboard
                                      ^                         |
                                      |---- calibration request -|
```

The ESP32 reads sensors on TCA9548A channels 0, 1, and 2. It saves the calibrated reference values in ESP32 flash memory and only changes a detected posture after it remains stable for 5 seconds.

## Project layout

| Path | Purpose |
| --- | --- |
| `Back_Posture_Monitoring_System/Back_Posture_Monitoring_System.ino` | Main ESP32 firmware. Upload this sketch. |
| `Back_Posture_Monitoring_System_Dashboard/server.js` | Node.js server, dashboard API, and calibration proxy. |
| `Back_Posture_Monitoring_System_Dashboard/public/index.html` | Browser dashboard. |
| `#include WiFi.h.txt` | Older/reference firmware copy. Do not upload this instead of the `.ino` file. |

## Required hardware

- ESP32 development board
- 3 x MPU6050 accelerometer/gyroscope modules
- 1 x TCA9548A I2C multiplexer
- Jumper wires and a suitable power supply
- A computer on the same Wi-Fi network as the ESP32 to run the dashboard server

### I2C wiring

| ESP32 | TCA9548A |
| --- | --- |
| GPIO 21 | SDA |
| GPIO 22 | SCL |
| 3.3 V / VIN as appropriate for the module | VCC |
| GND | GND |

Connect one MPU6050 to each TCA9548A channel:

- Upper-back sensor: `SD0` / channel 0
- Middle-back sensor: `SD1` / channel 1
- Lower-back sensor: `SD2` / channel 2

All MPU6050 modules use the default I2C address `0x68`; the multiplexer allows them to share the same address. The code uses multiplexer address `0x70`.

## Software requirements

- Arduino IDE with an ESP32 board package installed
- ArduinoJson library (install from Arduino IDE Library Manager)
- Node.js and npm (current LTS recommended)

The dashboard dependencies are already described in `package.json`: Express, Socket.IO, Axios, and body-parser.

## Setup for a new network

The ESP32 and dashboard computer **must be on the same local network**. DHCP IP addresses can change after router/device restarts, so update the values below whenever needed.

### 1. Set the ESP32 Wi-Fi and dashboard-server IP

Edit `Back_Posture_Monitoring_System/Back_Posture_Monitoring_System.ino`:

```cpp
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverURL = "http://YOUR_COMPUTER_IP:3000/posture";
```

`YOUR_COMPUTER_IP` is the IPv4 address of the computer that runs `server.js`, for example `192.168.1.82`. On Windows, run `ipconfig` and use the active Wi-Fi adapter's **IPv4 Address**. Do not use `localhost` or `127.0.0.1` here: from the ESP32, those mean the ESP32 itself.

### 2. Upload and find the ESP32 IP

Upload the `.ino` sketch, then open Serial Monitor at **115200 baud**. After it connects, it prints:

```text
ESP32 IP : 192.168.x.x
```

### 3. Set the ESP32 IP used for dashboard calibration

Edit `Back_Posture_Monitoring_System_Dashboard/server.js`:

```js
const ESP32_IP = "YOUR_ESP32_IP";
```

Use the address printed in Serial Monitor. This setting is required for the dashboard's **Calibrate** button. The ESP32 runs its calibration endpoint on port 80, so no port is added in this value.

## Start the dashboard

In PowerShell:

```powershell
cd .\Back_Posture_Monitoring_System_Dashboard
npm install
npm start
```

Open `http://localhost:3000` on the dashboard computer. To view it from another device on the same network, open `http://YOUR_COMPUTER_IP:3000` and allow Node.js through the Windows Firewall if prompted.

## First-use procedure

1. Wire the hardware and attach the three sensors in their intended upper/middle/lower positions.
2. Configure the Wi-Fi and IP addresses above.
3. Start the dashboard server.
4. Upload/reset the ESP32 and confirm that it prints `3 MPU6050 Ready` without `MPU6050 Read Error!`.
5. Open the dashboard and confirm it changes from `Waiting` to live values.
6. Sit in a correct, neutral posture and press **Calibrate** on the dashboard.
7. Remain still during the five-second countdown. The reference values are stored in ESP32 flash and restored after a reboot.

Recalibrate whenever sensor placement changes or a new wearer uses the system.

## Values that can be tuned

Change these constants in `Back_Posture_Monitoring_System.ino` to adjust the system's sensitivity:

| Setting | Current value | Effect |
| --- | ---: | --- |
| `PITCH_THRESHOLD` | `8.0` degrees | Forward/back tilt sensitivity. Smaller = more sensitive. |
| `ROLL_THRESHOLD` | `6.0` degrees | Left/right tilt sensitivity. Smaller = more sensitive. |
| `ALIGNMENT_THRESHOLD` | `5.0` degrees | Difference allowed between back sections. Smaller = more sensitive. |
| `BAD_DELAY` | `5000` ms | How long a posture must persist before the status changes. |
| `SEND_INTERVAL` | `500` ms | Frequency of dashboard updates. |
| `Wire.begin(21,22)` | GPIO 21/22 | ESP32 SDA/SCL pins; change only if rewired. |
| `TCAADDR` / `MPU_ADDR` | `0x70` / `0x68` | I2C addresses; change only if hardware address jumpers differ. |

## Dashboard API

| Endpoint | Method | Purpose |
| --- | --- | --- |
| `/posture` | POST | ESP32 sends current posture JSON here. |
| `/api/posture` | GET | Returns the latest received posture JSON. |
| `/calibrate` | POST | Dashboard server asks the ESP32 to calibrate. |
| `/` | GET | Displays the dashboard. |

## Important handoff notes

- The Wi-Fi name/password and IP addresses are currently written directly in the firmware. Replace them before sharing the project or uploading it on another network. Do not commit real Wi-Fi passwords to a public repository.
- The dashboard only reports live values after the ESP32 can reach `serverURL`. Check the computer IP, ESP32 Wi-Fi connection, and Windows Firewall first if it remains on `Waiting`.
- `ESP32_IP` is only used for calibration; `serverURL` is the address used for sensor data. Both settings are needed.
- The main firmware's `getPostureStatus()` currently associates positive pitch with `RIGHT LEAN`, negative pitch with `LEFT LEAN`, negative roll with `FORWARD SLOUCH`, and positive roll with `BACKWARD LEAN`. Verify the labels with the physical mounting orientation before relying on them; this mapping may need correction for the intended posture definitions.
- The file `#include WiFi.h.txt` contains a different older version of the firmware and different IP/threshold values. Use the `.ino` sketch as the source of truth.

## Troubleshooting

| Problem | Check |
| --- | --- |
| `MPU6050 Read Error!` | Confirm power/GND, SDA/SCL wiring, TCA9548A address `0x70`, and that sensors are on channels 0–2. |
| ESP32 never connects to Wi-Fi | Recheck `ssid` and `password`; ensure a 2.4 GHz network is available. |
| Dashboard stays on `Waiting` | Start `npm start`, verify `serverURL` uses the dashboard computer's current IP, and allow port 3000 through the firewall. |
| Calibrate button says ESP32 not reachable | Update `ESP32_IP` using Serial Monitor output; ensure both devices are on the same network. |
| Status is incorrect | Recalibrate while sitting correctly; then tune thresholds and verify the pitch/roll label mapping. |

