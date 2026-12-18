# PowerRAID Embedded Controller Firmware (`firmware/`)

This directory contains the C++ firmware for the onboard **ESP32-S3-WROOM-1** microcontroller on the PowerRAID V2 backplane. Built with [PlatformIO](https://platformio.org/) using the Arduino-ESP32 framework.

Current release: **v0.8.4** (API protocol 6).

---

## Features

- **Interleaved I2C Telemetry:** Decodes Lite-On PS-2122-3H / PS-2751 proprietary registers across 3 PSU slots with safe 80 ms request spacing.
- **Dynamic Active-Count Policy:** Automatically selects optimal active PSU count (1, 2, or 3) to minimize wall AC loss based on calibrated crossover thresholds.
- **Redundancy Management:** Configurable N+1 or N+2 failover with real-time health supervision and fault ride-through.
- **Web API & SSE Telemetry:** REST API endpoints and Server-Sent Events (SSE) live data stream at `/api/v1/monitor/stream`.
- **Embedded Web UI (`pramon`):** Serves the pre-compiled Svelte frontend directly from flash.
- **OTA Updates:** HTTP multipart firmware upload to `/api/v1/ota` with automatic restart (see below).
- **WiFi Provisioning:** Simple USB serial console setup (`wifi connect "SSID" "password"`).

---

## Hardware Pinout (PowerRAID V2 Backplane)

| Signal | PSU 1 GPIO | PSU 2 GPIO | PSU 3 GPIO | Description |
| :--- | :---: | :---: | :---: | :--- |
| `PRESENT#` | 9 | 12 | 41 | Card-edge presence detection (active LOW) |
| `PSOK` | 10 | 13 | 42 | Module DC power good status (active HIGH) |
| `PSON#` | 11 | 39 | 38 | Main 12V output enable (active LOW open-drain) |

Shared system signals:
- **`PS_INTERRUPT`**: GPIO 40 (PSU fault alert)
- **`I2C_ENABLE`**: GPIO 21 (TXS0102 level-shifter enable)
- **`SDA / SCL`**: GPIO 47 / 48 (5V I2C bus to server PSUs)
- **Default I2C Addresses:** PSU 1 (`0x58`), PSU 2 (`0x59`), PSU 3 (`0x5A`)

---

## Building from Source

### Prerequisites
- [PlatformIO Core (CLI)](https://docs.platformio.org/en/latest/core/installation/index.html) or VSCode with PlatformIO extension.
- [Bun](https://bun.sh/) to install the locked `pramon` dependencies. Pre-compiled web assets are not guaranteed in a clean checkout; the PlatformIO pre-build script builds the UI and regenerates `src/generated/` from `pramon/`.

### Compilation
```sh
# Install locked web UI dependencies first (from the firmware/ directory)
(cd ../pramon && bun install --frozen-lockfile)

# Compile firmware image (env: powerraid_firmware)
pio run

# Flash device via USB-C (hold BOOT1 button while connecting)
pio run -t upload

# Open serial console monitor (115200 baud)
pio device monitor
```

The dashboard displays the firmware version reported by `/api/v1/info`, which comes from the `PRAMON_FW_VERSION` build setting (falling back to `config.h`), not the `pramon` package version.

---

## Flashing Pre-Compiled Release Binaries

The pre-compiled release archive is `firmware.zip` at the repository root. It holds `bootloader.bin`, `partitions.bin`, `firmware.bin`, `LICENSE`, and this README at the archive root (no enclosing directory). Flash the three binaries via `esptool`:

```sh
esptool.py --chip esp32s3 -p /dev/ttyACM0 -b 921600 write_flash \
  0x0 bootloader.bin 0x8000 partitions.bin 0x10000 firmware.bin
```

If an OTA data partition (`boot_app0.bin`) is desired at offset `0xe000`, it can be taken from the standard ESP32 Arduino framework (`tools/partitions/boot_app0.bin`). Initial flashing with only the three binaries above boots successfully.

---

## Over-The-Air (OTA) Updates

OTA runs on the same HTTP API (port 80). Upload only the application image `firmware.bin` (for example `.pio/build/powerraid_firmware/firmware.bin`); do not upload `firmware.zip`, `bootloader.bin`, or `partitions.bin`.

The upload request must:

- be a `POST` multipart form to `/api/v1/ota` with the image in field `firmware`;
- include the confirmation header `X-PowerRAID-OTA: 1` (missing or different header returns HTTP 403 `confirmation-required`);
- include a valid session token when a password is configured, in `X-PowerRAID-Auth: <token>` (a leading `Bearer ` is also accepted in that header). The firmware does not use HTTP Basic auth, so `curl -u` does not work. Obtain a token through the SRP login flow (`/api/v1/auth/challenge` then `/api/v1/auth/login`) or from an unlocked `pramon` dashboard; session tokens live in RAM and are invalidated by a reboot. If no password is configured, no authentication header is needed. A telemetry-public setting grants read-only access and does not permit OTA.

Open bridge (no password configured):

```sh
curl -H 'X-PowerRAID-OTA: 1' \
  -F 'firmware=@.pio/build/powerraid_firmware/firmware.bin' \
  http://<powerraid-ip>/api/v1/ota
```

Password-protected bridge:

```sh
curl -H 'X-PowerRAID-OTA: 1' \
  -H "X-PowerRAID-Auth: $TOKEN" \
  -F 'firmware=@.pio/build/powerraid_firmware/firmware.bin' \
  http://<powerraid-ip>/api/v1/ota
```

A successful response contains `"ok":true`, `"result":"accepted"`, and `"rebootMs":1000`. There is no separate confirmation endpoint; the `X-PowerRAID-OTA: 1` header is the confirmation, and the firmware immediately schedules an automatic restart about one second after accepting the upload.

### 12 V output during an OTA restart

On v0.8.4, the firmware stores the active PSON mask before a software reset and restores it early during boot. In our tests, the 12 V output was maintained throughout the OTA update and controller restart. An OTA restart invalidates existing login sessions.

Flashing over USB-C uses a separate reset path and can interrupt the 12 V output; disconnect the load or ensure that it tolerates an interruption when using serial flashing.

Licensed under Apache-2.0.
