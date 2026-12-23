# ESP32-C3 Keychain — UI & Interaction Specification (v1.0.0)

## 1. Hardware & Display Layout
* **Microcontroller:** ESP32-C3 Super Mini (4MB Flash, `min_spiffs` A/B OTA partitions)
* **Display:** 0.96" SSD1306 Monochrome OLED (`128 × 64` pixels, I2C `0x3C`)
* **Controls (5 Tactile Buttons, Active LOW with `INPUT_PULLUP`):**
  * `UP` (`GPIO 0`)
  * `DOWN` (`GPIO 1`)
  * `LEFT` (`GPIO 2`)
  * `RIGHT` (`GPIO 3`)
  * `SELECT` (`GPIO 4` — RTC Deep Sleep Wake Pin)

---

## 2. Screen Regions
The `128 × 64` display is divided into two functional zones depending on the active mode:

1. **Top Status Bar (`128 × 12` px, `Y: 0..11`)**
   * **Visibility:** Visible on **Main Menu**, **Animation Settings**, **OTA Update**, and **About** screens; **hidden** during **Animation Playback**.
   * **Left Side (`X: 0`):** Wi-Fi radio state (`WiFi: OFF` by default, `WiFi: ON` only during OTA checks).
   * **Right Side (`X: 90..127`):** Battery icon & percentage (`[100%]`).
   * **Divider:** 1px horizontal line at `Y: 12`.

2. **Main Content Area (`128 × 51` px in Menus / Full `128 × 64` px in Animation Mode)**
   * Displays full-screen centered GIF animations when the status bar is hidden.
   * Displays scrollable menus, setting toggles, OTA progress bars, and device metadata when the status bar is visible.

---

## 3. Power & State Machine Flow

```text
┌──────────────────────────────────────────────────────────┐
│                 DEEP SLEEP (~10 µA)                      │
│          OLED Panel Off (SSD1306_DISPLAYOFF)             │
└────────────────────────────┬─────────────────────────────┘
                             │  Press SELECT (GPIO 4 LOW)
                             ▼
                  [ ESP32-C3 Wakes Up ]
                             │
         ┌───────────────────┴───────────────────┐
         │ (Short Wake < 800ms)                  │ (Long Hold >= 800ms)
         ▼                                       ▼
┌─────────────────────────┐             ┌─────────────────────────────────┐
│  1. ANIMATION PLAYER    │             │  2. MAIN MENU                   │
│  • Status Bar HIDDEN    │             │  [WiFi:OFF]          [Bat:100%] │
│  • Plays Default GIF    │             ├─────────────────────────────────┤
│  • Left/Right: Swap GIF │             │  > Animation                    │
│  • Hold Select: Menu    │             │    Update                       │
│  • Timeout ──► Sleep    │             │    About                        │
└─────────────────────────┘             └───────┬─────────┬─────────┬─────┘
                                                │         │         │
                               ┌────────────────┘         │         └────────────┐
                               ▼                          ▼                      ▼
                    ┌─────────────────────┐    ┌─────────────────────┐  ┌──────────────────┐
                    │ 3A. ANIM SETTINGS   │    │ 3B. OTA UPDATE      │  │ 3C. ABOUT        │
                    │ > Default: Heart    │    │  • WiFi ON          │  │  • FW: v1.0.0    │
                    │   Timeout: 15s      │    │  • Pull GitHub OTA  │  │  • Slot: app0    │
                    │   Auto-Cycle: Off   │    │  • WiFi OFF         │  │  • GIFs: 3       │
                    │   Back              │    │  • Back to Menu     │  │  • Back          │
                    └─────────────────────┘    └─────────────────────┘  └──────────────────┘
