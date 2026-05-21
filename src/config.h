#pragma once

// ── Pin-Definitionen HX711 ────────────────────────────────────────────────────
// DOUT (Datenleitung des HX711)
#define HX711_DOUT_PIN  4
// SCK  (Taktleitung des HX711)
#define HX711_SCK_PIN   5

// ── HX711-Kalibrierung ────────────────────────────────────────────────────────
// Kalibrierungsfaktor – muss pro Gerät mit einem bekannten Gewicht angepasst
// werden (Einheit: Rohwert pro Gramm).
#define HX711_CALIBRATION_FACTOR  420.0f

// Offset des Tara-Wertes (Rohwert bei 0 g, wird beim Start gesetzt)
#define HX711_TARE_OFFSET         0L

// Anzahl der Messungen, die für den Mittelwert herangezogen werden
#define HX711_AVERAGE_SAMPLES     10

// ── ESP-NOW ───────────────────────────────────────────────────────────────────
// Broadcast-MAC-Adresse (alle Geräte empfangen diese Nachrichten)
#define ESPNOW_BROADCAST_MAC  {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}

// Kanalnummer für ESP-NOW / WiFi-AP
#define WIFI_CHANNEL  1

// ── Zeitkonstanten ────────────────────────────────────────────────────────────
// Wie lange (ms) nach dem Start auf CANDIDATE-Nachrichten gewartet wird,
// bevor die Master-Wahl abgeschlossen ist.
#ifndef DISCOVERY_WINDOW_MS
#define DISCOVERY_WINDOW_MS  5000UL
#endif

// Intervall (ms), in dem Slaves ihr Gewicht senden
#ifndef WEIGHT_REPORT_INTERVAL_MS
#define WEIGHT_REPORT_INTERVAL_MS  500UL
#endif

// Intervall (ms), in dem der aktuelle Master seine Präsenz für neu startende Knoten ankündigt
#ifndef MASTER_ANNOUNCE_INTERVAL_MS
#define MASTER_ANNOUNCE_INTERVAL_MS  2000UL
#endif

// Intervall (ms), in dem jeder Knoten seine Schalterstellung erneut einliest
#ifndef POSITION_SCAN_INTERVAL_MS
#define POSITION_SCAN_INTERVAL_MS  2000UL
#endif

// ── WiFi-Zugangspunkt (Master) ────────────────────────────────────────────────
#ifndef AP_SSID
#define AP_SSID      "Radlastwaage"
#endif

#ifndef AP_PASSWORD
#define AP_PASSWORD  "radlast1"
#endif

#ifndef WEB_SERVER_PORT
#define WEB_SERVER_PORT  80
#endif

#ifndef OTA_FIRMWARE_PATH
#define OTA_FIRMWARE_PATH  "/firmware.bin"
#endif

#ifndef OTA_FIRMWARE_ROUTE
#define OTA_FIRMWARE_ROUTE  "/ota/firmware.bin"
#endif

#ifndef OTA_UPLOAD_ROUTE
#define OTA_UPLOAD_ROUTE  "/ota/upload"
#endif

#ifndef OTA_REPORT_ROUTE
#define OTA_REPORT_ROUTE  "/ota/report"
#endif

#ifndef OTA_MASTER_URL
#define OTA_MASTER_URL  "http://192.168.4.1"
#endif

#ifndef OTA_SLAVE_STAGGER_DELAY_MS
#define OTA_SLAVE_STAGGER_DELAY_MS  5000UL
#endif

#ifndef OTA_REMOTE_REPORT_TIMEOUT_MS
#define OTA_REMOTE_REPORT_TIMEOUT_MS  180000UL
#endif

#ifndef OTA_SELF_UPDATE_DELAY_MS
#define OTA_SELF_UPDATE_DELAY_MS  1500UL
#endif

#ifndef OTA_WIFI_CONNECT_TIMEOUT_MS
#define OTA_WIFI_CONNECT_TIMEOUT_MS  30000UL
#endif

// ── Systemweite Konstanten ────────────────────────────────────────────────────
// Anzahl der Knoten (ESP32-S3-Geräte) im System
#ifndef NUM_NODES
#define NUM_NODES  4
#endif

// Maximale Anzahl Millisekunden, nach denen ein Knoten als offline gilt
#define NODE_TIMEOUT_MS  3000UL

// ── Rad-Positions-Zuweisung via GPIO-Schalter ─────────────────────────────────
// Zwei Schalter werden an die nachfolgenden GPIO-Pins angeschlossen und legen
// per Schalterstellung fest, welche Rad-Position dieser Knoten hat.
// Beide Pins werden mit internem Pull-Up konfiguriert:
//   Schalter offen  → HIGH (logisch 0 / nicht ausgewählt)
//   Schalter geschlossen → LOW  (logisch 1 / ausgewählt)
//
// POSITION_PIN_FRONT_REAR:  LOW = Hinten (rear),  HIGH = Vorne (front)
// POSITION_PIN_LEFT_RIGHT:  LOW = Rechts (right), HIGH = Links (left)
//
// Sich ergebende Kombinationen:
//   FRONT_REAR=HIGH, LEFT_RIGHT=HIGH  →  VL (Vorne Links)
//   FRONT_REAR=HIGH, LEFT_RIGHT=LOW   →  VR (Vorne Rechts)
//   FRONT_REAR=LOW,  LEFT_RIGHT=HIGH  →  HL (Hinten Links)
//   FRONT_REAR=LOW,  LEFT_RIGHT=LOW   →  HR (Hinten Rechts)
//
// WICHTIG: GPIO 6-11 sind auf dem ESP32-WROOM-32 für den internen SPI-Flash
// reserviert und dürfen NICHT als GPIO verwendet werden (führt zu Absturz).
// Für ESP32-S3 können GPIO 6/7 genutzt werden; für ESP32-WROOM-32 z.B. 16/17.
#ifndef POSITION_PIN_FRONT_REAR
#define POSITION_PIN_FRONT_REAR  16
#endif

#ifndef POSITION_PIN_LEFT_RIGHT
#define POSITION_PIN_LEFT_RIGHT  17
#endif
