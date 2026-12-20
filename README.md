# Affordable Wheel Load Scale

![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange?style=for-the-badge&logo=platformio)
![ESP-NOW](https://img.shields.io/badge/ESP--NOW-Mesh%20Telemetry-1f6feb?style=for-the-badge)
![HX711](https://img.shields.io/badge/HX711-Load%20Cell%20ADC-0f766e?style=for-the-badge)
![Web UI](https://img.shields.io/badge/Web%20UI-Live%20Dashboard-e11d48?style=for-the-badge)

A low-cost wireless DIY wheel load scale for four wheels based on ESP32, HX711, and half-bridge load cells. The system measures each wheel position individually, sums the values automatically, and displays the result directly in the browser without any extra app or PC software.

The focus of this project is a setup that can be built from standard off-the-shelf parts. A budget of around 100 euros is realistic for the electronics, sensors, and small parts if low-cost ESP32, HX711, and SC134H-compatible half-bridge components are used. Depending on the materials you choose, the mechanical platforms can also be built very simply and at low cost.

## At A Glance

- You build four flat measuring platforms, one for each wheel.
- Each platform uses one ESP32, one HX711 module, and four half-bridge load cells.
- The four nodes discover each other wirelessly and elect a master automatically.
- The master starts a local Wi-Fi network with a built-in web interface.
- In the browser you can see live wheel loads, total weight, axle loads, and calibration controls.

## Who This Is For

This project is aimed at makers who want to build a simple and affordable wheel load scale without investing in expensive industrial hardware. Even if you are not deeply involved in the firmware, this README should make it clear what is being built, which parts you need, and what the overall process looks like.

## UI Preview

The interface runs directly on the automatically elected master node. The branding points to BabyPowderStudios, while the actual measuring logic remains fully local on the device.

![Dashboard preview](docs/assets/dashboard-preview.png)

## What You Get

- a wheel load scale for four wheel positions: `VL`, `VR`, `HL`, `HR`
- automatic discovery and aggregation of all four measuring nodes
- no manual master configuration
- a live dashboard in the browser at `http://babypowderstudios.local`
- global tare and per-wheel calibration through the web interface
- offline detection if a node fails or becomes unreachable

The firmware and UI use the German abbreviations `VL`, `VR`, `HL`, and `HR` for the wheel positions.

## Estimated Cost

Pricing depends heavily on the source of components, the platform material, and the enclosure or frame design. For the electronics and sensors, the following range is a practical guideline:

| Component | Quantity | Typical Price |
| --- | --- | --- |
| ESP32 boards | 4 | about 24 to 32 euros |
| HX711 modules | 4 | about 6 to 12 euros |
| Half-bridge load cells, for example SC134H | 16 | about 40 to 60 euros |
| Switches, wiring, screws, and small parts | 1 set | about 10 to 20 euros |

That puts the practical target range for electronics, sensors, and small parts at roughly 80 to 120 euros. With a simple wood or steel platform design, the full build can still remain well within the low-cost DIY range.

## How The System Works

1. Each wheel sits on its own small measuring platform.
2. Every platform measures its local load and sends the data wirelessly.
3. One of the four ESP32 boards automatically takes over the master role.
4. Only that master provides the Wi-Fi network and web interface.
5. In the browser, all four values are shown together as one complete wheel load measurement.

## What You Need

Each wheel platform requires:

- 1 ESP32
- 1 HX711 module
- 4 half-bridge load cells with at least 200 kg capacity per cell, for example SC134H
- 1 mechanical platform or base plate for exactly one wheel
- 2 switches to select the wheel position
- wiring, screws, nuts, washers, and other mounting hardware

For the complete system, that means:

- 4 ESP32 boards
- 4 HX711 modules
- 16 half-bridge load cells
- 4 wheel platforms
- one full set of wiring and mounting hardware

You can find the detailed hardware list, wiring notes, and pin mapping in [docs/hardware-and-wiring.md](docs/hardware-and-wiring.md).

## Quick Start

### 1. Build The Hardware

- Build four identical wheel platforms.
- Wire four half-bridge load cells per platform into one HX711.
- Connect the HX711 and position switches to the ESP32.
- Use the two switches to set whether the platform is `VL`, `VR`, `HL`, or `HR`.

The full wiring details are documented in [docs/hardware-and-wiring.md](docs/hardware-and-wiring.md).

### 2. Install PlatformIO

You can either use the PlatformIO extension in VS Code or install PlatformIO Core locally.

Note for this Windows environment: if `pio` is not available in the PATH, the commands usually work through `python -m platformio`.

### 3. Flash The Firmware To All Four Nodes

All four nodes use the same firmware.

```bash
python -m platformio run -e esp32s3
python -m platformio run -e esp32s3 -t upload
```

If `pio` is available on your machine, you can run the same commands with it directly.

### 4. Check The Serial Output

```bash
python -m platformio device monitor -b 115200
```

Important startup messages include:

- detected wheel position
- local MAC address
- master election result
- HX711 status
- ongoing weight readings

### 5. Connect To The Dashboard

After startup, one node automatically becomes the master. That master starts the `Radlastwaage` access point. The dashboard is then reachable locally at `http://babypowderstudios.local`.

## Operation And Calibration

Operation is handled entirely through the web interface.

- The dashboard shows individual wheel loads, total weight, axle loads, and cross weights.
- The calibration panel is collapsed by default so tare and calibration actions are not triggered accidentally.
- The global `Alle Nullpunkte setzen` action lives inside the calibration area.
- A separate firmware panel accepts a `firmware.bin` upload on the master and rolls the update out to all four nodes.

Recommended calibration workflow for each wheel:

1. Fully unload the platform.
2. In the web interface, run `Tara setzen` for the correct wheel position.
3. Place a known reference weight on the platform.
4. Enter the weight in kilograms.
5. Trigger `Kalibrieren`.
6. Repeat for all four wheel positions.

If the calibration or zero point is obviously wrong, the `Werkseinstellungen` action in the UI can be used to reset the stored state in flash.

### Firmware Update Over The Dashboard

If all four nodes are online, the master dashboard can distribute a new firmware image to the whole system:

1. Build the firmware so that a fresh `firmware.bin` exists.
2. Open the dashboard on the current master node.
3. In the `Firmware-Update` panel, upload the generated `firmware.bin`.
4. The master stores the file locally, instructs the slave nodes to fetch it, and updates itself last.

If not all four nodes are online, the upload is rejected so the system does not end up with mixed firmware versions.

## GitHub Releases For End Users

This repository includes a GitHub Actions release pipeline for version tags. Maintainers only need to push a version tag such as:

```bash
git tag v1.2.3
git push origin v1.2.3
```

That workflow builds the `esp32s3` PlatformIO environment, creates a GitHub release, and uploads ready-to-use firmware assets.

Each tagged release contains:

- `radlastwaage-vX.Y.Z-firmware.bin`: the application image for the built-in dashboard OTA updater
- `radlastwaage-vX.Y.Z-merged.bin`: a full flash image for browser-based flashers that accept one local `.bin` at address `0x0`
- `radlastwaage-vX.Y.Z-esp-web-tools-manifest.json`: a manifest for ESP Web Tools-compatible installer pages
- `radlastwaage-vX.Y.Z-bootloader.bin`, `radlastwaage-vX.Y.Z-partitions.bin`, and `radlastwaage-vX.Y.Z-boot_app0.bin`: low-level recovery images
- `radlastwaage-vX.Y.Z-sha256.txt`: checksums for all published files

For non-technical users, the easiest no-install workflow is:

1. Open the GitHub release for the desired version.
2. Download `radlastwaage-vX.Y.Z-merged.bin`.
3. Flash that file with a browser-based ESP flasher that supports a local file and flash address `0x0`.
4. After the initial install, later fleet updates can be rolled out from the dashboard using the release `firmware.bin`.

If you later host an ESP Web Tools installer page, the release manifest can be used directly there as well.

## Documentation Structure

This README is intentionally kept as a quick project overview. The deeper technical details are moved into separate documents:

- [docs/hardware-and-wiring.md](docs/hardware-and-wiring.md): hardware list, SC134H half-bridge wiring, HX711 connection, pin mapping, and switch logic
- [docs/software-architecture.md](docs/software-architecture.md): system architecture, master election, ESP-NOW communication, data flow, configuration parameters, and project structure
- [docs/assets/dashboard-preview.html](docs/assets/dashboard-preview.html): static preview template for the screenshot

## Project Structure

```text
.
├── platformio.ini
├── docs
│   ├── assets
│   ├── hardware-and-wiring.md
│   └── software-architecture.md
├── src
└── test
```

## Tests

The native tests cover the hardware-independent core of the project, including master election, message structure, weight aggregation, calibration logic, and HTML generation.

```bash
python -m platformio test -e native
```

The native test run requires a local C and C++ compiler. If `gcc` and `g++` are not in the PATH, the test environment will not start.

## Troubleshooting

### No Weight Is Displayed

- Check the wiring between the load cells, HX711, and ESP32.
- Check the serial output to verify that the HX711 is detected correctly.
- Make sure the platform can move mechanically as intended and is not binding.

### Not All Wheels Show Up Online

- Verify that the same firmware is running on all four nodes.
- Check the switch positions for `VL`, `VR`, `HL`, and `HR`.
- Check whether individual nodes appear as offline in the serial output or dashboard.

### The Wheel Position Is Wrong

- Check the two position switches.
- Compare the switch configuration with the table in [docs/hardware-and-wiring.md](docs/hardware-and-wiring.md).

### The Weight Values Look Wrong

- Start with a new tare.
- Then recalibrate with a known reference weight.
- Pay special attention to the wiring of the four half-bridge cells on each platform.

For a German guide to the build, wiring and calibration, see [DIY-Radlastwaage bauen](https://www.babypowderstudios.de/wissensdatenbank/diy-radlastwaage/).

## Lizenz

This repository is licensed under MIT. See [LICENSE](LICENSE) for details.
