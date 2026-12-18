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

> [!WARNING]
> Any firmware change (OTA update or USB-C serial flashing) can interrupt the 12 V output. Do not assume the load stays powered during or after an update, and do not treat USB flashing as a safe substitute.

Schedule a maintenance window and power down or disconnect the load before any firmware change unless it is confirmed to tolerate a 12 V drop.

The OTA restart happens immediately after the accepted upload rather than waiting for outputs to be turned off. On v0.8.4, the firmware attempts a best-effort early restore: before a software reset it stores the active PSON mask, and the next boot restores that mask before the boot LED animation when the reset was a software reset, the saved mask is valid, and in automatic mode the motherboard `PS_ON#` request is still asserted. This is not a guarantee: PSU hold-up and ATX converter behavior can still let 12 V dip or drop during reset, and the saved handoff is consumed once.

The first OTA flash from older firmware (such as v0.8.3) has no saved handoff because the old firmware does not write it, so that restart cannot attempt the early restore and may drop 12 V. Later OTA updates from v0.8.4 onward use the best-effort handoff, and a reboot still invalidates any login session. USB-C serial flashing also resets the controller and can drop 12 V; use the same maintenance-window precautions.

Licensed under Apache-2.0.
