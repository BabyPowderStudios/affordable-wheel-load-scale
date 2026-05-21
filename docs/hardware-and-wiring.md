# Hardware And Wiring

This page bundles the technical hardware documentation for the wheel load scale. If you want to understand what the project does and how the low-cost DIY approach is intended, start with the [README](../README.md).

## Overview

The system consists of four identical measuring nodes. Each node measures exactly one wheel position and consists of:

- 1 ESP32
- 1 HX711 module
- 4 half-bridge load cells
- 1 load platform for exactly one wheel
- 2 switches for position selection

The mechanical design is intentionally not fixed. That makes it easy to adapt the build to your vehicle and budget using wood, steel, or another simple platform design.

## Hardware Per Measuring Node

- 1x ESP32
- 1x HX711 module
- 4x half-bridge load cells, for example SC134H
- minimum load cell capacity: 200 kg per individual half-bridge cell
- 1x mechanical platform or base plate for exactly one wheel
- 2x switches for position selection
- screws, nuts, washers, spacers, and other mounting hardware
- suitable wiring for ESP32, HX711, and load cells

## Hardware For The Complete System

- 4x ESP32 boards
- 4x HX711 modules
- 16x half-bridge load cells with at least 200 kg capacity each
- 4x wheel platforms
- screws and other mounting hardware for all four platforms

## Load Cell Wiring

For the half-bridge load cells used in this project, such as the SC134H, the datasheet states:

- each individual load cell is a 3-wire half bridge
- color coding: `W = White`, `R = Red`, `B = Black`
- the datasheet names the resulting bridge outputs as `E+`, `E-`, `S+`, and `S-`
- the SC134H is explicitly specified as `4 units per set`

This is important: a single SC134H is not connected directly to the HX711. For each wheel scale, four half-bridge cells must first be combined into one complete Wheatstone full bridge. Only that 4-cell assembly provides the four required bridge outputs:

- `E+` = Excitation+
- `E-` = Excitation-
- `S+` = Signal+
- `S-` = Signal-

The finished 4-cell bridge is then connected to the HX711:

- full bridge `E+` to HX711 `E+`
- full bridge `E-` to HX711 `E-`
- full bridge `S+` to HX711 `A+`
- full bridge `S-` to HX711 `A-`

Practical consequences for the build:

- do not wire all four half-bridge cells in parallel
- do not connect a single half bridge directly to `E+`, `E-`, `A+`, `A-` on the HX711
- the four cells must be wired together so they form exactly one full bridge with `E+`, `E-`, `S+`, and `S-`
- for the internal interconnection of the four cells, the SC134H datasheet wiring diagram is the authoritative reference

In short: each measuring node uses four SC134H half bridges that are first combined into one full bridge, and only that finished full bridge is connected to one HX711 module.

## Pin Mapping Per Node

| Signal | Default Pin | Source |
| --- | --- | --- |
| HX711 DOUT | GPIO 4 | `HX711_DOUT_PIN` |
| HX711 SCK | GPIO 5 | `HX711_SCK_PIN` |
| Position switch Front/Rear | GPIO 16 | `POSITION_PIN_FRONT_REAR` |
| Position switch Left/Right | GPIO 17 | `POSITION_PIN_LEFT_RIGHT` |

## Switch Logic For Wheel Position

Both position pins use the internal pull-up resistors.

| Front/Rear | Left/Right | Position |
| --- | --- | --- |
| HIGH | HIGH | VL |
| HIGH | LOW | VR |
| LOW | HIGH | HL |
| LOW | LOW | HR |

## Practical Notes For The Mechanical Build

- Each platform should apply force as evenly as possible to all four half-bridge cells.
- Mechanical preload and side loads distort the measurement much more than small software errors.
- Screws, contact surfaces, and spacers are not secondary details, they are part of the measuring system.
- For a low-cost DIY build, a properly bolted steel or wooden structure with repeatable load transfer is often sufficient.

## Further Documentation

- For the overall project overview: [README](../README.md)
- For firmware and communication details: [software-architecture.md](software-architecture.md)