# 📡 ESP32-S3 WiFi + BLE All-in-One Test Suite

> A complete hardware validation suite for the **ESP32-S3** — tests WiFi, BLE, MQTT, file transfer, OTA, stress testing, and more — all controlled from a built-in web dashboard or Serial Monitor.

---

## 📸 Screenshots

> **Add your own screenshots here.** See [How to add images](#how-to-add-images-to-github) at the bottom of this file.

| Web Dashboard — Overview | Results Tab | Config Tab |
|:---:|:---:|:---:|
| ![Overview](images/dashboard_overview.png) | ![Results](images/dashboard_results.png) | ![Config](images/dashboard_config.png) |

| BLE Tab | Serial Monitor | nRF Connect App |
|:---:|:---:|:---:|
| ![BLE](images/dashboard_ble.png) | ![Serial](images/serial_monitor.png) | ![nRF](images/nrf_connect.png) |

---

## ✨ Features

| Category | What it tests |
|---|---|
| **WiFi** | STA connect, AP mode, AP+STA, HTTP GET, TCP, UDP/NTP, MQTT, file transfer, RSSI/range, reconnect, ping, multi-device, OTA |
| **BLE** | Advertising, short message, long message (chunked), edge cases, file transfer to phone, range, security info, performance, reconnect |
| **File System** | LittleFS create/read/write, upload from browser (drag-drop), download to browser, URL download, delete |
| **OTA** | Flash .bin from URL, flash .bin from browser file upload |
| **Stress** | 24–72h WiFi stress, 24–48h BLE stress, combined WiFi+BLE |
| **System** | Free heap, min heap, chip temperature, uptime monitoring |

---

## 📁 Repository Structure

```
ESP32-S3-TestSuite/
│
├── ESP32-S3_Testing_BLE-WIFI-MQTT.ino   ← Main firmware (C++ / Arduino)
├── dashboard.h                           ← Web dashboard HTML/CSS/JS
├── README.md                             ← This file
│
└── images/                               ← Screenshots folder (add your own)
    ├── dashboard_overview.png
    ├── dashboard_results.png
    ├── dashboard_config.png
    ├── dashboard_ble.png
    ├── serial_monitor.png
    └── nrf_connect.png
```

> ⚠️ **The `.ino` file and `dashboard.h` must always be in the same folder.** Arduino IDE requires the folder name to match the `.ino` filename.

---

## 🛒 Hardware Required

| Item | Notes |
|---|---|
| ESP32-S3 dev board | Any variant — DevKitC, XIAO, Feather, etc. |
| USB cable | Data cable (not charge-only) |
| PC/Mac/Linux | Arduino IDE 2.x installed |

---

## ⚙️ Arduino IDE Setup

### Step 1 — Install ESP32 board support

1. Open Arduino IDE → **File → Preferences**
2. In **Additional Boards Manager URLs**, paste:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Go to **Tools → Board → Boards Manager** → search `esp32` → Install **esp32 by Espressif Systems**

### Step 2 — Install required libraries

Open **Tools → Manage Libraries** and install:

| Library | Author | Version |
|---|---|---|
| **ArduinoJson** | Benoit Blanchon | 7.x |
| **PubSubClient** | Nick O'Leary | latest |

### Step 3 — Board settings

Go to **Tools** and set:

| Setting | Value |
|---|---|
| Board | `ESP32S3 Dev Module` |
| Partition Scheme | `Huge APP (3MB No OTA / 1MB SPIFFS)` ← **critical** |
| Upload Speed | `921600` |
| USB CDC On Boot | `Enabled` |

> ⚠️ **Without the correct Partition Scheme, LittleFS has no space and all file operations will silently fail.**

### Step 4 — Open the project

1. Download/clone this repository
2. Open `ESP32-S3_Testing_BLE-WIFI-MQTT.ino` in Arduino IDE
3. `dashboard.h` must be in the **same folder** — Arduino IDE will show both tabs automatically

### Step 5 — Flash

1. Connect ESP32-S3 via USB
2. Select the correct COM port under **Tools → Port**
3. Click **Upload** (→ arrow button)
4. Open **Tools → Serial Monitor**, set baud to **115200**

---

## 🚀 How to Use

### Connect to the ESP32

After flashing, the ESP32 creates a WiFi hotspot:

| Setting | Value |
|---|---|
| **WiFi SSID** | `ESP32-S3-TestSuite` |
| **WiFi Password** | `test12345` |
| **Web Dashboard** | http://192.168.4.1 |
| **mDNS** | http://esp32test.local |

1. On your phone or PC, connect to WiFi `ESP32-S3-TestSuite`
2. A browser should open automatically (captive portal)
3. If not, open a browser and go to **http://192.168.4.1**

### Connect to your router (optional but recommended for internet tests)

1. Open the web dashboard → **⚙️ Config tab**
2. Enter your router SSID and password
3. Click **Save + Connect Now**
4. The ESP32 will connect to your router while keeping its own hotspot ON

---

## 📶 WiFi Test Guide

| Button / Key | What it does |
|---|---|
| **STA Connect** / `1` | Connect to router using saved SSID/password |
| **AP Info** / `2` | Show hotspot IP, password, connected clients |
| **AP+STA** / `3` | Show both AP and STA status |
| **HTTP GET** / `4` | Fetch http://httpbin.org/get and check for 200 OK |
| **TCP** / `5` | Open TCP socket to example.com:80 |
| **UDP/NTP** / `6` | Send NTP request to pool.ntp.org:123 |
| **MQTT** / `7` | Full MQTT connect → subscribe → publish test |
| **File Create** / `8` | Create 300-line test file on LittleFS |
| **Range/RSSI** / `9` | Read current signal strength |
| **Reconnect** / `0` | Disconnect and reconnect to router |
| **Ping/IP** / `P` | Show IP, gateway, DNS, RSSI |
| **Multi-Device** / `M` | Show how many devices are on the AP |
| **OTA Info** / `O` | Show OTA endpoints |
| **Power/Health** / `H` | Heap, temperature, filesystem usage |

---

## 🔵 BLE Test Guide

### Setup — install nRF Connect

Download **nRF Connect for Mobile** (free):
- [Android — Google Play](https://play.google.com/store/apps/details?id=no.nordicsemi.android.mcp)
- [iOS — App Store](https://apps.apple.com/app/nrf-connect-for-mobile/id1054362403)

### Connect via nRF Connect

1. Open nRF Connect → **Scanner tab**
2. Find **`ESP32-S3-Test`** → tap **Connect**
3. Tap the service: `4fafc201-1fb5-459e-8fcc-c5c9c331914b`
4. **Subscribe to TX** (the notify characteristic — tap the ↓ arrow icon):
   - UUID: `beb5483e-36e1-4688-b7f5-ea07361b26a8`
5. Now you will see all messages the ESP32 sends

### BLE UUIDs

| Role | UUID |
|---|---|
| Service | `4fafc201-1fb5-459e-8fcc-c5c9c331914b` |
| TX (ESP32 → Phone, notify) | `beb5483e-36e1-4688-b7f5-ea07361b26a8` |
| RX (Phone → ESP32, write) | `6e400002-b5a3-f393-e0a9-e50e24dcca9e` |

### Send a message from phone → ESP32

In nRF Connect, tap the **↑ (write)** button on the RX characteristic and type any text. You will see it appear in the Serial Monitor and the Results tab.

### BLE File Transfer (ESP32 → Phone)

1. Click **File TX** button in the BLE tab (or press `e` in Serial)
2. In nRF Connect, you will see the file arrive in chunks on the TX characteristic
3. Protocol: `FILE:SIZE=X:CHUNKS=Y:NAME=filename` → chunks → `FILE:END`

### BLE File Transfer (Phone → ESP32)

Write to the RX characteristic in this order:
```
FILE:SIZE=1234:CHUNKS=5:NAME=test.txt     ← header first
hello world chunk 1                        ← data chunks
hello world chunk 2
...
FILE:END                                   ← finish
```
The file is saved to LittleFS and appears in the **📁 Files tab**.

| Button / Key | What it does |
|---|---|
| **Advertising** / `a` | Restart BLE advertising |
| **Short MSG** / `b` | Send "Hello from ESP32-S3!" to phone |
| **Long MSG** / `c` | Send multi-chunk message (200B chunks) |
| **Edge Cases** / `d` | Send empty string, special chars, 10-burst |
| **File TX** / `e` | Send file from LittleFS to phone |
| **Range** / `f` | Check BLE connection / range status |
| **Security** / `g` | Show security mode info |
| **Performance** / `h` | Send 50 packets, measure throughput |
| **Reconnect** / `j` | Info on reconnect behaviour |

---

## 📨 MQTT Test Guide

### Default broker (no setup needed)

The firmware uses **HiveMQ public broker** by default — free, no account needed, works immediately.

| Setting | Value |
|---|---|
| **Broker host** | `broker.hivemq.com` |
| **Port** | `1883` |
| **Publish topic** | `esp32s3/test/pub` |
| **Subscribe topic** | `esp32s3/test/sub` |

### Step 1 — Run the MQTT test

1. Make sure the ESP32 is connected to your router (STA connected)
2. Click **MQTT** button in the web dashboard (or press `7` in Serial)
3. The ESP32 will:
   - Connect to `broker.hivemq.com:1883`
   - Subscribe to `esp32s3/test/sub`
   - Publish `{"device":"ESP32-S3","uptime":Xs}` to `esp32s3/test/pub`
4. Results appear in the Results tab

### Step 2 — Watch messages in a browser (MQTT WebSocket)

Go to: **https://www.hivemq.com/demos/websocket-client/**

Fill in:
| Field | Value |
|---|---|
| Host | `broker.hivemq.com` |
| Port | `8884` (WebSocket TLS) |
| ClientID | any random text |

Click **Connect** → then **Add New Topic Subscription** → type `esp32s3/test/pub` → **Subscribe**.

Now click MQTT in the dashboard — you will see the ESP32 message appear live in your browser! ✅

### Step 3 — Send a message from browser → ESP32

In the same HiveMQ WebSocket client:
- Topic: `esp32s3/test/sub`
- Message: `Hello from browser!`
- Click **Publish**

Check your Serial Monitor — you will see:
```
┌─[MQTT RX]────────────
│ Topic: esp32s3/test/sub
│ Data : Hello from browser!
└──────────────────────
```

### Step 4 — Use MQTT Explorer (desktop app, recommended)

Download free: **https://mqtt-explorer.com/**

| Field | Value |
|---|---|
| Host | `broker.hivemq.com` |
| Port | `1883` |
| Protocol | `mqtt://` |

Connect → you will see all topics live. Click `esp32s3/test/pub` to see ESP32 messages.

### Change broker from the web dashboard

1. Go to **⚙️ Config tab** → **MQTT Broker** section
2. Enter your own broker host and port
3. Click **Save MQTT**
4. Run the MQTT test again

### Alternative free brokers

| Broker | Host | Port | Notes |
|---|---|---|---|
| HiveMQ | `broker.hivemq.com` | `1883` | Default, most reliable |
| EMQX | `broker.emqx.io` | `1883` | Good alternative |
| Mosquitto | `test.mosquitto.org` | `1883` | Sometimes slow |

---

## 📁 File Transfer Guide

### Upload file from PC/phone → ESP32

1. Open dashboard → **📶 WiFi tab** → **File Manager** section
2. Drag and drop a file onto the upload area, or click **Choose File**
3. Click **⬆ Upload to ESP32**
4. A progress bar shows upload progress
5. File is saved to LittleFS and appears in the file list

### Download file from ESP32 → PC/phone

In the file list, click **⬇ Download** next to any file name. The browser will save it.

### Download a file from URL → ESP32

This lets the ESP32 fetch a file from the internet or your PC directly:

1. On your PC, open a terminal in the folder with your file and run:
   ```
   python -m http.server 8080
   ```
2. Find your PC IP address (e.g. `192.168.1.100`)
3. In the dashboard → WiFi tab → **Download from URL** section:
   - URL: `http://192.168.1.100:8080/yourfile.txt`
   - Save as: `yourfile.txt`
4. Click **Fetch to ESP32**

---

## ⚡ OTA Firmware Update Guide

### Method 1 — From URL (no cable needed)

1. In Arduino IDE: **Sketch → Export Compiled Binary** → saves a `.bin` file
2. Serve it: open terminal in that folder → `python -m http.server 8080`
3. Dashboard → **WiFi tab** → OTA section → enter URL → click **OTA from URL**
4. Board flashes and reboots automatically

### Method 2 — Browser file upload

1. Export `.bin` from Arduino IDE as above
2. Dashboard → WiFi tab → **Pick .bin file** → click **Flash .bin file**

---

## 🖥️ Serial Monitor Guide

Open Arduino IDE → **Tools → Serial Monitor → 115200 baud**

Press any key followed by Enter:

```
╔════════════════════════════════════════════════════════╗
║     ESP32-S3 Test Suite v13  —  Serial Menu            ║
╠═══════════════ WiFi Tests ═════════════════════════════╣
║  1 STA Connect   2 AP Info   3 AP+STA   4 HTTP         ║
║  5 TCP           6 UDP/NTP   7 MQTT     8 File Create  ║
║  9 Range/RSSI    0 Reconnect P Ping/IP  M Multi-Device ║
║  O OTA Info      H Power/Health                        ║
╠═══════════════ BLE Tests ══════════════════════════════╣
║  a Advertising   b Short MSG  c Long MSG  d Edge Cases ║
║  e File TX       f Range      g Security  h Perf       ║
║  j Reconnect info                                      ║
╠═══════════════ Other ══════════════════════════════════╣
║  i Combined WiFi+BLE     s/S WiFi Stress start/stop    ║
║  t/T BLE Stress start/stop                             ║
║  W WiFi Config Wizard  N AP-Only  V STA-Only  B AP+STA ║
║  r Status    m Menu    X Clear results                 ║
╚════════════════════════════════════════════════════════╝
```

### Set WiFi credentials via Serial

Press `W` + Enter → type your router SSID → Enter → type password → Enter. The ESP32 connects immediately.

---

## 🔥 Stress Test Guide

### WiFi Stress (target 24–72 hours)

1. Make sure STA is connected to your router
2. Dashboard → **🔥 Stress tab** → click **▶ Start** under WiFi Stress
3. Every 200ms, the ESP32 opens a TCP connection to example.com and counts success/fail
4. Results update every 100 packets in the Results tab
5. Click **⏹ Stop** when done

### BLE Stress (target 24–48 hours)

1. Connect a phone via nRF Connect first
2. Dashboard → Stress tab → click **▶ Start** under BLE Stress
3. Every 25ms, the ESP32 sends a packet to the phone via BLE notify
4. If the phone disconnects, stress stops automatically

---

## 🐛 Troubleshooting

| Problem | Solution |
|---|---|
| `'asyncfunction' does not name a type` | `dashboard.h` is missing from the same folder as the `.ino` |
| LittleFS fails to mount | Set partition: **Tools → Partition Scheme → Huge APP (3MB No OTA / 1MB SPIFFS)** |
| Upload button does nothing | This was a known bug (fixed in v13). Make sure you have the latest code |
| Dashboard freezes after 10+ results | Fixed in v13 (`DynamicJsonDocument`). Update your code |
| Serial keys not working | Fixed in v13 (`addLog` no longer floods serial). Update your code |
| MQTT FAIL state=-2 | Router not connected — run STA Connect first |
| MQTT FAIL state=-4 | Broker unreachable — check internet connection |
| BLE not found in nRF Connect | Run **Advertising** test first, or press `a` in Serial |
| OTA fails | Must be on same WiFi network, or broker has internet access |

---

## 📤 How to Push This to GitHub

### First time setup (one-time)

1. Create a free account at **https://github.com**
2. Install Git: **https://git-scm.com/downloads**
3. Open a terminal and set your name:
   ```bash
   git config --global user.name "Your Name"
   git config --global user.email "your@email.com"
   ```

### Create the GitHub repository

1. Go to **https://github.com/new**
2. Repository name: `ESP32-S3-TestSuite`
3. Description: `WiFi + BLE + MQTT all-in-one test firmware for ESP32-S3`
4. Set to **Public** (so others can use it)
5. ✅ Check **Add a README file** — NO (we already have one)
6. Click **Create repository**

### Push your code

Open terminal in your project folder and run these commands one by one:

```bash
# 1. Start git in your project folder
git init

# 2. Add all files
git add .

# 3. Save with a message
git commit -m "Initial release - ESP32-S3 WiFi+BLE+MQTT Test Suite v13"

# 4. Link to your GitHub repo (replace YOUR_USERNAME)
git remote add origin https://github.com/YOUR_USERNAME/ESP32-S3-TestSuite.git

# 5. Push to GitHub
git branch -M main
git push -u origin main
```

Done! Your code is now on GitHub. ✅

### After making changes (future updates)

```bash
git add .
git commit -m "Describe what you changed"
git push
```

---

## 🖼️ How to Add Images to GitHub

### Step 1 — Take screenshots

Take screenshots of:
- The web dashboard (all tabs)
- Serial Monitor output
- nRF Connect app connected to ESP32
- The ESP32 board itself (optional)

### Step 2 — Create the images folder

In your project folder, create a folder called **`images`** and put all screenshots inside it.

```
ESP32-S3-TestSuite/
├── ESP32-S3_Testing_BLE-WIFI-MQTT.ino
├── dashboard.h
├── README.md
└── images/
    ├── dashboard_overview.png
    ├── dashboard_results.png
    ├── dashboard_config.png
    ├── dashboard_ble.png
    ├── serial_monitor.png
    └── nrf_connect.png
```

### Step 3 — Push images to GitHub

```bash
git add images/
git commit -m "Add screenshots"
git push
```

### Step 4 — Images appear automatically in README

The README already has this code at the top — it will show your images automatically once they are in the `images/` folder:

```markdown
![Overview](images/dashboard_overview.png)
```

> 💡 **Tip:** Name your screenshot files exactly as listed above and they will appear in the README table automatically.

---

## 📌 Recommended GitHub Topics

After creating your repo, click the ⚙️ gear icon next to **About** on your repo page and add these topics so others can find your project:

```
esp32  esp32-s3  arduino  wifi  bluetooth  ble  mqtt  iot  embedded  littlefs  ota
```

---

## 📜 License

This project is open source under the **MIT License** — anyone can use, modify, and share it freely.

```
MIT License — Copyright (c) 2025
Permission is granted to use this software freely without restriction.
```

---

## 🤝 Contributing

Pull requests are welcome. To contribute:

1. Fork this repository (click **Fork** button on GitHub)
2. Make your changes
3. Open a **Pull Request** describing what you changed

---

## 📬 Support

If you find a bug or have a question, open an **Issue** on GitHub:
**https://github.com/YOUR_USERNAME/ESP32-S3-TestSuite/issues**

---

*Built for ESP32-S3 · Arduino IDE 2.x · v13*
