# Orchid Tower firmware

Firmware for the Orchid Tower smart orchid planter: an ESP32-S3 (Lonely Binary N16R8) that runs the
watering pump and the grow lights, and serves its own web app.

## How updates work

1. A change is pushed to `main` (anything under `OrchidTower/`).
2. GitHub Actions compiles it (`.github/workflows/build.yml`) and publishes a Release named with the
   date and build number, e.g. `v2026.12.06.3`, with `OrchidTower.ino.bin` attached.
3. On a tower, **Setup → Firmware → Check for updates → Update now**. The tower downloads the release,
   installs it and restarts. Towers also check once a day and show a banner when an update is ready.

## Building by hand (Arduino IDE)

Open `OrchidTower/OrchidTower.ino`. Tools: Board **ESP32S3 Dev Module**, USB CDC On Boot **Enabled**,
Flash Size **16MB**, PSRAM **OPI PSRAM**, Partition Scheme **16M Flash (3MB APP/9.9MB FATFS)**.
Hand-built firmware reports its version as `dev`.

## Wiring

GPIO 4 → pump switch PWM · GPIO 5 → light switch PWM · GPIO 48 → on-board RGB status LED.
