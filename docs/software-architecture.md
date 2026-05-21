# Software Architecture

This page describes the technical architecture of the firmware. For a quick project overview, cost expectations, and the general build concept, start with the [README](../README.md).

## Architecture Overview

Four identical ESP32 nodes form one distributed wheel load scale. Each node measures exactly one wheel position, sends its value over ESP-NOW, and can become the master if needed. The elected master serves the web interface and aggregates all measurement values.

```mermaid
flowchart LR
    subgraph Nodes[Four identical ESP32 nodes]
        VL[ESP32 VL\nHX711 + sensor platform]
        VR[ESP32 VR\nHX711 + sensor platform]
        HL[ESP32 HL\nHX711 + sensor platform]
        HR[ESP32 HR\nHX711 + sensor platform]
    end

    VL <-- ESP-NOW --> VR
    VL <-- ESP-NOW --> HL
    VL <-- ESP-NOW --> HR
    VR <-- ESP-NOW --> HL
    VR <-- ESP-NOW --> HR
    HL <-- ESP-NOW --> HR

    Master[Automatically elected master\nSoftAP + HTTP + mDNS]
    Browser[Smartphone or laptop\nLive dashboard]

    VL --> Master
    VR --> Master
    HL --> Master
    HR --> Master
    Master --> Browser
```

## Runtime Flow

1. Each node reads its wheel position from two switches.
2. Each node starts ESP-NOW and sends a `CANDIDATE` message.
3. After `DISCOVERY_WINDOW_MS`, the node with the highest MAC address wins.
4. The master starts SoftAP, mDNS, and the HTTP server, then sends `MASTER_ANNOUNCE` periodically.
5. Nodes that start later detect the active master and immediately work as slaves.
6. Slaves send `WEIGHT_REPORT` messages cyclically.
7. The master aggregates the values and updates the browser interface through `/data`.

## Roles And Communication

### Master Election

Master election is implemented in `src/master_election.*`.

- startup window: `DISCOVERY_WINDOW_MS = 5000 ms`
- winner: highest MAC address, compared lexicographically
- roles: `UNDECIDED`, `MASTER`, `SLAVE`
- during runtime: the current master sends a heartbeat every `MASTER_ANNOUNCE_INTERVAL_MS`

### ESP-NOW Message Types

The central message structure is `EspNowMessage` in `src/weight_data.h`.

| Type | Purpose |
| --- | --- |
| `CANDIDATE` | master candidacy at startup |
| `WEIGHT_REPORT` | weight report from a slave node |
| `ACK` | reserved or optional |
| `TARE_COMMAND` | tare all nodes at the same time |
| `CALIBRATION_TARE` | tare for a specific wheel position |
| `CALIBRATION_WEIGHT` | reference weight for per-wheel calibration |
| `MASTER_ANNOUNCE` | presence signal from the current master |

The tests ensure that `EspNowMessage` remains within the ESP-NOW limit of 250 bytes.

## Measurement And Signal Processing

The HX711 integration lives in `src/hx711_reader.h`.

- non-blocking `begin()`: loads calibration and tare from NVS without waiting for the sensor
- IIR low-pass filter with `FILTER_ALPHA = 0.15`
- `tare()` stores the offset persistently in NVS
- `set_calibration_factor()` stores the calibration factor persistently in NVS
- `get_raw_value()` is used for calibration with a reference weight
- if the HX711 does not respond, the last valid measurement remains available

### Persistent Data In Flash

The following values are stored per node through `Preferences`:

- calibration factor
- tare offset

Resetting to factory defaults removes both values.

## Web Interface

The HTTP server runs only on the elected master and is started in `src/web_server.cpp`.

### Network Settings

| Setting | Value |
| --- | --- |
| SSID | `Radlastwaage` |
| Password | `radlast1` |
| Port | `80` |
| mDNS | `http://babypowderstudios.local` |
| Wi-Fi and ESP-NOW channel | `1` |

The interface uses BabyPowderStudios branding. The logo in the UI links to `https://babypowderstudios.com`.

### What The Dashboard Shows

- individual weights for `VL`, `VR`, `HL`, and `HR`
- total weight in the center
- front axle and rear axle including percentage of total weight
- cross value `VL + HR`
- cross value `VR + HL`
- offline state if a node has not been seen for longer than `NODE_TIMEOUT_MS = 3000 ms`
- calibration collapsed by default
- global tare action inside the calibration area

### HTTP Endpoints

| Route | Function |
| --- | --- |
| `/` | HTML dashboard |
| `/data` | JSON live data for the UI |
| `/tare` | global tare for all nodes |
| `/calibrate/tare?pos=VL` | tare for a single wheel position |
| `/calibrate/weight?pos=VL&weight=123.4` | calibration with a reference weight in kg |
| `/calibrate/reset` | clears calibration values |

The UI updates every second through JavaScript using `fetch('/data')`.

## Configuration

The most important build parameters are defined in `platformio.ini`.

| Parameter | Default Value | Meaning |
| --- | --- | --- |
| `NUM_NODES` | `4` | number of expected nodes |
| `DISCOVERY_WINDOW_MS` | `5000` | duration of the initial master search |
| `WEIGHT_REPORT_INTERVAL_MS` | `500` | report interval for slaves |
| `MASTER_ANNOUNCE_INTERVAL_MS` | `2000` | heartbeat interval of the current master |
| `POSITION_SCAN_INTERVAL_MS` | `2000` | interval for re-reading the switch position |
| `AP_SSID` | `Radlastwaage` | name of the access point |
| `AP_PASSWORD` | `radlast1` | password of the access point |
| `WEB_SERVER_PORT` | `80` | HTTP port |

### Note About The PlatformIO Environment

The firmware environment is currently named `esp32s3`, but in `platformio.ini` it is configured with `board = esp32dev`. Before flashing, verify that this board selection matches the hardware you are actually using.

## Project Structure

```text
.
├── platformio.ini
├── src
│   ├── config.h
│   ├── espnow_handler.cpp/.h
│   ├── hx711_reader.h
│   ├── main.cpp
│   ├── master_election.cpp/.h
│   ├── web_server.cpp/.h
│   └── weight_data.cpp/.h
└── test
    ├── test_calibration
    ├── test_html
    ├── test_master_election
    └── test_weight_data
```

### File Responsibility Overview

| File | Responsibility |
| --- | --- |
| `src/main.cpp` | startup sequence, role behavior, main loop, measurement, and web logic |
| `src/config.h` | pins, default values, timing, and AP configuration |
| `src/hx711_reader.h` | HX711 access, filtering, and NVS persistence |
| `src/espnow_handler.*` | broadcast, peer management, and receive callback |
| `src/master_election.*` | automatic master selection |
| `src/web_server.*` | HTML UI, JSON endpoint, and HTTP routes |
| `src/weight_data.*` | data types, MAC helpers, and aggregation helpers |

## Tests

The native tests cover the hardware-independent core of the project:

- wheel position mapping and MAC helpers
- total weight and position aggregation
- message types and ESP-NOW size limits
- master election and active master detection
- HTML generation for the web interface
- calibration logic

Run the tests with:

```bash
python -m platformio test -e native
```

## Further Documentation

- For the project overview: [README](../README.md)
- For hardware and wiring details: [hardware-and-wiring.md](hardware-and-wiring.md)