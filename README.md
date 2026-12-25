# 2lu Keychain — System Architecture & BLE Protocol Specification

## 1. High-Level System Overview
The **2lu Keychain** ecosystem consists of two parts communicating over **Bluetooth Low Energy (BLE)**:
1. **Companion App (Android / Desktop):** Handles heavy processing—converting GIFs/images into 1-bit `128×64` `.kgif` files, generating scannable UPI QR bitmaps, rendering Emergency Contact (ICE) cards, scanning Wi-Fi QR codes, tracking GPS location on BLE signal drops, and fetching local weather.
2. **ESP32-C3 Keychain Firmware:** Acts as a low-power OLED display controller, LittleFS storage manager, button-driven mini-game console, and BLE peripheral. It does **no** image resizing, QR encoding, or HTTP weather parsing—it simply renders pre-packed `128×64` bitmaps and executes REST-style BLE commands.

---

## 2. BLE GATT Service & Packet Framing
- **Advertised Name:** `2lu Keychain`
- **Service UUID:** `6E400001-B5A3-F393-E0A9-E50E24DCCA9E`
- **Characteristics:**
  - `CHAR_CMD` (`6E400002-...` — *Write*): Text commands from Phone → ESP32 (e.g., `GET /info`).
  - `CHAR_DATA` (`6E400003-...` — *Write Without Response*): Raw binary stream from Phone → ESP32 for `.kgif` files and RAM QR buffers (sent in ~240–500 byte chunks).
  - `CHAR_EVENT` (`6E400004-...` — *Notify*): Text responses and events from ESP32 → Phone.
- **Notification Framing Rule:** Every notification sent from ESP32 → Phone **must end with `\n`** (and may be split into 20-byte BLE chunks). The app buffers incoming bytes until `\n` before parsing.

---

## 3. Storage & Animation Ordering Architecture (`/gifs`)

### A. `.kgif` Binary File Format (12-Byte Header + Raw Frames)
Every stored animation or card has a **unique `uint16_t` numeric ID** embedded inside its header and is saved on LittleFS as `/gifs/<id>.kgif` (e.g., `/gifs/10.kgif`):

| Offset | Size | Field | Description |
| :--- | :--- | :--- | :--- |
| `0..3` | 4 B | Magic | ASCII `'K'`, `'G'`, `'I'`, `'F'` |
| `4` | 1 B | Width | `128` |
| `5` | 1 B | Height | `64` |
| `6` | 1 B | Frames | `1` (static card) or `2..255` (animation) |
| `7..8` | 2 B | Delay | Little-endian milliseconds per frame (e.g., `80`) |
| `9..10` | 2 B | **GIF ID** | Little-endian unique numeric ID (`10+` for user GIFs) |
| `11` | 1 B | Reserved | `0x00` |
| `12..` | `1024 × N` | Pixel Data | Horizontal 1-bit MSB-first bitmap (`1024` bytes per frame) |

*(Friendly display names are stored only on the phone; the ESP32 only tracks numeric IDs.)*

### B. How Animation Ordering Works (`/gifs/order.txt`)
- `/gifs/order.txt` is a plain-text manifest on LittleFS listing **one numeric ID per line** in the exact display sequence:
  ```text
  10
  12
  11
  ```
- **Boot & Carousel Playback:**
  1. On startup (or whenever `order.txt` changes), the ESP32 reads `/gifs/order.txt` into its active playlist array.
  2. It loads the **Default Boot ID** (saved in NVS) first, and pressing `NEXT` / `PREV` (or enabling Auto-Cycle) steps through the IDs in the exact order listed in `order.txt`.
- **Upload Flow:**
  1. Phone sends `POST /gifs/<id>:<byteLen>`, streams binary chunks on `CHAR_DATA`, and sends `POST /gifs/commit`.
  2. ESP32 saves `/gifs/<id>.kgif`, appends `<id>` to `/gifs/order.txt` (if not already present), reloads the playlist, and notifies the phone with `200 INFO:...`.
- **Reorder Flow:**
  1. Phone sends `PUT /gifs/order:12,10,11`.
  2. ESP32 overwrites `/gifs/order.txt` with `12\n10\n11\n`, reloads the playlist order without touching any `.kgif` files, and replies with `200 INFO:...`.
- **Delete Flow:**
  1. Phone sends `DELETE /gifs/<id>`.
  2. ESP32 deletes `/gifs/<id>.kgif`, removes `<id>` from `/gifs/order.txt`, reloads the playlist, and replies with `200 INFO:...`.

---

## 4. Special Display Modes (RAM QR & Hidden Emergency Card)

### A. Dynamic UPI QR (RAM-Only, 60-Second Auto-Revert)
- **Why RAM:** Temporary payment QRs with specific amounts shouldn't wear out LittleFS flash or pollute `order.txt`.
- **Flow:**
  1. Phone sends `POST /qr/temp:1024`, streams `1024` raw OLED bytes on `CHAR_DATA`, and sends `POST /gifs/commit`.
  2. ESP32 copies those `1024` bytes into a dedicated RAM buffer, wakes the OLED immediately, and displays the QR code for **60 seconds**.
  3. After 60 seconds (or when the user presses any button on the keychain), the ESP32 discards the temporary overlay and returns to the normal animation screen.

### B. Hidden Emergency Contact Card (`/gifs/emergency.kgif`)
- **Why Hidden:** Keeps personal medical/contact details out of the normal GIF carousel while remaining accessible offline anytime.
- **Flow:**
  1. Phone sends `POST /gifs/emergency:1036`, streams the `.kgif` bytes, and sends `POST /gifs/commit:emergency`.
  2. ESP32 saves `/gifs/emergency.kgif` on LittleFS **without adding it to `/gifs/order.txt`**.
  3. Triggering a secret hardware button combo on the keychain (e.g., **Triple-Press `SELECT`** or **`NEXT + PREV` chord**) opens `/gifs/emergency.kgif` on the OLED until dismissed with `SELECT_LONG`.

---

## 5. Complete REST-Style BLE Command Reference

### Phone → ESP32 (`CHAR_CMD`)

| Method | Command Format | ESP32 Action | Response (`CHAR_EVENT`) |
| :--- | :--- | :--- | :--- |
| **`GET`** | `GET /info` | Gather battery %, FW version, free LittleFS KB, `order.txt` IDs, and NVS settings. | `200 INFO:...` |
| **`PUT`** | `PUT /settings/bright:<0-2>` | Set OLED contrast (`Low` / `Med` / `High`) & save to NVS. | `200 OK:/settings/bright:<v>` |
| **`PUT`** | `PUT /settings/vol:<0-3>` | Set buzzer volume (`Mute` / `Low` / `Med` / `High`) & save to NVS. | `200 OK:/settings/vol:<v>` |
| **`PUT`** | `PUT /settings/time:<sec>` | Set OLED sleep timeout (`5..60s`) & save to NVS. | `200 OK:/settings/time:<v>` |
| **`PUT`** | `PUT /settings/cycle:<0\|1>` | Enable/disable auto-cycling through `order.txt` & save to NVS. | `200 OK:/settings/cycle:<v>` |
| **`PUT`** | `PUT /settings/default:<id>` | Set default boot GIF ID in NVS & switch to it immediately. | `200 OK:/settings/default:<id>` |
| **`PUT`** | `PUT /gifs/order:<id1,id2,...>` | Rewrite `/gifs/order.txt` and reload playlist order. | `200 INFO:...` |
| **`POST`** | `POST /gifs/<id>:<byteLen>` | Open `/gifs/<id>.kgif` for incoming `CHAR_DATA` binary stream. | `200 OK:/gifs/ready` |
| **`POST`** | `POST /gifs/commit` | Close `/gifs/<id>.kgif`, append `<id>` to `order.txt`, reload playlist. | `200 INFO:...` |
| **`POST`** | `POST /gifs/emergency:<byteLen>` | Open `/gifs/emergency.kgif` for incoming binary stream. | `200 OK:/gifs/ready` |
| **`POST`** | `POST /gifs/commit:emergency` | Close `/gifs/emergency.kgif` (do **not** add to `order.txt`). | `200 OK:/gifs/emergency` |
| **`POST`** | `POST /qr/temp:1024` | Prepare 1024B RAM buffer for temporary UPI QR stream. | `200 OK:/qr/ready` |
| **`POST`** | `POST /alarm/esp:<1\|0>` | Start (`1`) or stop (`0`) Find-Keychain buzzer & OLED flash. | `200 OK:/alarm/esp:<v>` |
| **`POST`** | `POST /sync:<unixTs>:<tempC>:<cond>` | Set RTC/system clock and update Home screen weather badge. | `200 OK:/sync:...` |
| **`POST`** | `POST /alert/call:<caller>` | Flash incoming caller banner & vibrate buzzer. | `200 OK:/alert/call:...` |
| **`POST`** | `POST /wifi:<ssid>:<pass>` | Store 2.4 GHz Wi-Fi credentials in NVS for OTA update. | `200 OK:/wifi:...` |
| **`POST`** | `POST /ota/start` | Connect to saved Wi-Fi and pull latest firmware binary from GitHub. | `200 OK:/ota/start` |
| **`DELETE`** | `DELETE /gifs/<id>` | Delete `/gifs/<id>.kgif`, remove `<id>` from `order.txt`, reload. | `200 INFO:...` |

### ESP32 → Phone (`CHAR_EVENT`, `\n`-terminated)

| Payload Format | Meaning |
| :--- | :--- |
| `200 INFO:<bat%>:<fw>:<freeKB>:<id1,id2,...>:<defaultId>:<bright>:<vol>:<timeSec>:<cycle>` | Full device telemetry, ordered ID list, and current NVS settings. |
| `200 OK:<route>` | Lightweight acknowledgment for setting mutations & transient actions. |
| `EVENT /ring_phone` | User triggered "Find My Phone" from the keychain hardware menu. |

---

## 6. Phone-Side Smart Finder & Adaptive GPS Logic
- **3-Sample RSSI Smoothing:** Averages the last 3 `readRssi()` readings (polled every 2 seconds) to drive the proximity radar without indoor reflection jitter.
- **Two-Tier Adaptive GPS:**
  - **Strong Signal (`RSSI >= -78 dBm`):** Uses low-power Wi-Fi/Cell network positioning every **30 seconds** to conserve phone battery.
  - **Weak Signal (`RSSI < -78 dBm`, with `4 dBm` hysteresis):** Switches to **2-second** high-accuracy satellite GPS so a precise coordinate and path-loss uncertainty radius (`3m–60m`) are already cached in local storage the instant Bluetooth disconnects.
