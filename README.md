# Hologram Box (ESP32 + 1.3" ST7789)

**Language:** English | [Türkçe (TR)](README.tr.md)

A Wi-Fi controlled **3D Hologram Display Box** powered by an **ESP32** and a **1.3" ST7789 (240×240 IPS)** screen using the *Pepper's Ghost* optical reflection illusion.  
Upload **photos** or **animated GIFs** directly from your phone or computer over Wi-Fi, crop them interactively to `240×240` in the browser, and store them permanently in the ESP32's internal **LittleFS** flash memory.

---

## Demo & Preview

<p align="center">
  <img src="media/preview.jpg" width="320" alt="Hologram Box Preview" />
</p>

- **[Watch Demo Video (`media/demo.mp4`)](media/demo.mp4)** *(720p vertical demo — ~5.8 MB; to embed an inline player on GitHub, drag & drop `media/demo.mp4` into the GitHub README editor)*

---

## Features

- **No Re-flashing Needed for Media:** Upload `.gif` animations or photos (`JPG`, `PNG`, `WebP`, etc.) over Wi-Fi and switch between saved files anytime.
- **Captive Portal Auto-Popup:** When using the ESP32's own Wi-Fi hotspot (`Hologram-Kutu`), phones/PCs automatically prompt you to sign in and redirect straight to `http://192.168.4.1`.
- **Home Wi-Fi + mDNS Support:** Optionally enter your 2.4 GHz Wi-Fi credentials to access the interface via local IP or `http://hologram.local`. Falls back automatically to Hotspot mode if unavailable.
- **Interactive 240×240 Touch Crop Editor:**
  - Drag with one finger (or mouse) to pan, pinch with two fingers or use the slider to zoom.
  - **Fit**, **Fill**, and **Rotate 90°** tools.
  - Photos are converted directly in the browser to `240×240` RGB565 (`.rgb`) for crisp display.
  - GIFs keep their full animation while being live-cropped and scaled on the ESP32.
- **Bilingual Mobile-First Web UI (`TR` / `EN`):** Built-in Turkish and English language toggle stored persistently on the ESP32, 100% offline with zero external libraries/CDNs.
- **Hologram Display Controls:** Persistent **Mirror Mode** (for 45° prism reflection), **Color Invert**, and **Screen Rotation** (`0°`, `90°`, `180°`, `270°`).

---

## DIY Optical Reflector Note (Handmade Transparent Plastic)

> [!NOTE]
> Because a commercial optical glass beam-splitter prism cube ("plasma/prism cube") could not be sourced, **the transparent optical reflector box was handmade using clear transparent plastic** (such as thin clear acrylic, PETG sheet, or rigid PVC/acetate cut and mounted at a **45° angle**).
>
> This DIY approach produces the exact same floating *Pepper's Ghost* 3D illusion at a fraction of the cost and can easily be cut to fit the 3D-printed housing.

---

## Bill of Materials (Components Used)

| Component | Specification / Notes | Qty |
| :--- | :--- | :---: |
| **ESP32 Development Board** | ESP32 DevKit V1 (30-pin / 38-pin, CP2102 or CH340 USB-UART) | 1 |
| **1.3" TFT IPS Display** | ST7789 driver, 240×240 resolution, SPI interface (7-pin no-CS or 8-pin with CS) | 1 |
| **3D-Printed Enclosure** | `bottom_body.stl`, `box.stl`, `lid.stl` (matte black PLA recommended to minimize glare) | 1 set |
| **Handmade Optical Reflector** | Clear transparent plastic sheet (cut for the 45° reflector / transparent window) | 1 |
| **Jumper Wires** | Female-to-Female (or soldered hookup wires) | 7–8 |
| **Power Supply** | Micro-USB / USB-C cable + 5V USB adapter or power bank | 1 |

---

## Wiring Diagram (ESP32 ↔ ST7789)

> [!CAUTION]
> Connect the ST7789 `VCC` pin **only to `3V3`**, never to `5V` / `VIN`, or the display may be damaged.  
> Also make sure **`BLK` (Backlight)** is connected to `3V3`; otherwise the screen remains dark.

| ST7789 Display Pin | Alternative Labels | ESP32 Pin | Description |
| :--- | :--- | :--- | :--- |
| **GND** | `-` | **GND** | Ground |
| **VCC** | `3V3` / `VIN` | **3V3** | 3.3V Power input |
| **SCL** | `SCK` / `SCLK` / `CLK` | **GPIO 18** | Hardware SPI Clock |
| **SDA** | `MOSI` / `DIN` | **GPIO 23** | Hardware SPI Data |
| **RES** | `RST` / `RESET` | **GPIO 4** | Display Reset |
| **DC** | `RS` / `A0` | **GPIO 2** | Data / Command select |
| **BLK** | `BL` / `LED` | **3V3** | Backlight LED (always on) |
| **CS** *(optional)* | `SS` | **GPIO 5** | Leave unconnected on 7-pin displays (`SPI_MODE3` is enabled in firmware) |

```text
   ESP32 DevKit V1              1.3" ST7789 (240x240)
  +---------------+            +---------------------+
  |           GND |----------->| GND                 |
  |           3V3 |----+------>| VCC                 |
  |               |    +------>| BLK                 |
  |       GPIO 18 |----------->| SCL  (SCK)          |
  |       GPIO 23 |----------->| SDA  (MOSI)         |
  |        GPIO 4 |----------->| RES  (RST)          |
  |        GPIO 2 |----------->| DC   (RS)           |
  |        GPIO 5 |---(opt.)-->| CS   (8-pin only)   |
  +---------------+            +---------------------+
```

---

## Repository Structure

```text
.
├── HologramBox/
│   └── HologramBox.ino   # ESP32 firmware (LittleFS, Captive Portal, Web UI, GIF/Photo engine)
├── media/
│   ├── demo.mp4          # Demo video (720p)
│   └── preview.jpg       # Project preview photo
├── bottom_body.stl       # 3D printable bottom base (holds ESP32 & wiring)
├── bottom_body.par       # Solid Edge CAD source for bottom base
├── box.stl               # 3D printable main housing
├── box.par               # Solid Edge CAD source for main housing
├── lid.stl               # 3D printable top lid / display frame
├── lid.par               # Solid Edge CAD source for top lid
├── README.md             # English documentation
└── README.tr.md          # Turkish documentation
```

---

## How to Build & Setup

### 1. 3D Print & Assemble the Handmade Plastic Reflector
1. Print `bottom_body.stl`, `box.stl`, and `lid.stl`. **Matte black filament** works best because dark inner walls prevent stray reflections and make the hologram pop.
2. Cut a clean, scratch-free piece of **clear transparent plastic** (e.g., thin clear acrylic, rigid PET/PVC sheet, or thick transparency film) to fit inside the viewing chamber at a **45° angle** relative to the `240×240` ST7789 screen.
   - *Tip:* The cleaner and flatter the plastic surface, the sharper the hologram reflection.

### 2. Wire the Electronics
1. Wire the ST7789 display to the ESP32 following the [Wiring Diagram](#wiring-diagram-esp32--st7789) above.
2. Place the ESP32 inside `bottom_body`, route the wires cleanly, and mount the ST7789 screen in the frame facing the 45° transparent plastic reflector.

### 3. Configure Arduino IDE & Flash the Firmware
1. **Install ESP32 Board Support:**
   - Open **File > Preferences**, add this URL to *Additional Boards Manager URLs*:
     ```text
     https://espressif.github.io/arduino-esp32/package_esp32_index.json
     ```
   - Open **Tools > Board > Boards Manager**, search for **`esp32`** (by *Espressif Systems*) and install it.
2. **Install Required Libraries** (**Tools > Manage Libraries**):
   - **`Adafruit GFX Library`** (by Adafruit)
   - **`Adafruit ST7735 and ST7789 Library`** (by Adafruit)
   - **`AnimatedGIF`** (by Larry Bank / bitbank2)
3. *(Optional)* Open [HologramBox/HologramBox.ino](HologramBox/HologramBox.ino) and set your **2.4 GHz** `WIFI_SSID` and `WIFI_PASS` at the top of the file. If left untouched, the ESP32 automatically starts in Hotspot mode.
4. Select the following under **Tools**:
   - **Board:** `ESP32 Dev Module`
   - **Partition Scheme:** **`No OTA (2MB APP/2MB SPIFFS)`** *(recommended to maximize LittleFS space for GIFs; `Default 4MB with spiffs` also works)*
   - **Upload Speed:** `921600` (drop to `115200` if flashing fails)
   - **Port:** Your ESP32's `COM` port
5. Click **Upload**.

### 4. Connect & Upload Your First Hologram
1. Power the ESP32 via USB.
2. On your phone or PC, connect to the Wi-Fi network **`Hologram-Kutu`** (Password: **`12345678`**) — or open `http://hologram.local` / the IP shown on the screen if you configured your home Wi-Fi.
3. A **Captive Portal** sign-in notification will pop up automatically and redirect you to the web UI (`http://192.168.4.1`).
4. Tap **Choose Photo or GIF** *(switch between `TR` and `EN` at the top-right)*, adjust the **240×240 Crop Editor**, and tap **Crop & Send to Display**.
5. Keep **Mirror Mode** enabled when viewing through the 45° plastic reflector so text and asymmetric animations appear the right way around.

> [!TIP]
> For the most convincing 3D hologram effect, use GIFs or photos with a **pure black background** (`#000000`), because black pixels emit almost no light on the reflector and only the glowing subject appears to float in mid-air.

---

## Troubleshooting

- **ESP32 COM port does not appear on Windows (yellow exclamation mark on `CP2102` in Device Manager):**  
  Download and extract the [Silicon Labs CP210x Universal Windows Driver](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers?tab=downloads), right-click `silabser.inf` → **Install**, then replug the ESP32.
- **Upload gets stuck on `Connecting........_____`:**  
  Hold the **BOOT** button on the ESP32 for ~2 seconds while `Connecting...` is printing, then release.
- **Gallery doesn't open inside the phone's Captive Portal popup:**  
  Some mobile OS captive portal mini-browsers restrict file picker access. Tap the top-right menu → **"Open in browser"** (or **"Use network as is"**) and open `http://192.168.4.1` in Chrome or Safari.
- **Garbled pixels or screen noise:**  
  Shorten jumper wires or lower `tft.setSPISpeed(40000000);` to `20000000` in `HologramBox.ino`.
- **Inverted colors:**  
  Toggle **Invert Colors** directly from the Web UI without re-flashing.
