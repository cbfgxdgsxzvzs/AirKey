# AirKey

**Offline, Air-Gapped Hardware Password Vault for ESP32-2432S028 (CYD)**

AirKey transforms a standard **ESP32 Cheap Yellow Display (CYD)** into a standalone, touch-operated credential vault. It is designed to keep sensitive emails, university portals, and technical account passwords completely isolated from cloud storage, browser autofill caches, and mobile clipboards.

> **Status:** `v1.0` — Standalone Air-Gapped Display Mode (Architecture ready for future `v2.0` USB HID Auto-Type integration).

---

## Why AirKey?
- **No Network Exposure:** Both Wi-Fi and Bluetooth radios are explicitly disabled and uninitialized at startup.
- **Zero Host Traces:** Passwords are never saved to PC/mobile storage, browsers, or system clipboards.
- **Physical PIN Gate:** Access to categories and accounts requires entering a master PIN via the resistive touch keypad.
- **Auto-Hide Protection:** Revealed passwords automatically clear from the display after 15 seconds (or immediately via the `HIDE NOW` button).
- **Categorized Navigation:** Clean touch UI structured as `Categories → Accounts → Temporary Reveal`.

---

## Hardware & Software Requirements

### Hardware
- **ESP32-2432S028 (CYD):** 2.8" TFT LCD (`ILI9341`) with `XPT2046` resistive touchscreen.
- **Data USB Cable:** Micro-USB or USB-C (depending on board revision) for flashing and power.

### Software & Libraries
- **Arduino IDE 2.x** (with `esp32 by Espressif Systems` board package).
- **`TFT_eSPI`** by Bodmer (configured using `config/User_Setup.h`).
- **`XPT2046_Touchscreen`** by Paul Stoffregen.

---

## Repository Structure

```text
AirKey/
├── README.md
├── .gitignore
├── config/
│   └── User_Setup.h      # Display & touch pin mapping for ESP32-2432S028
└── firmware/
    └── airkey.ino        # Main firmware (PIN keypad, radio kill, UI, auto-hide)
