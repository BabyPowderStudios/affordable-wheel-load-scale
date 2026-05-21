#ifndef NATIVE_TEST
#include <Arduino.h>
#include <HTTPClient.h>
#include <SPIFFS.h>
#include <Update.h>
#include <WiFi.h>
#include <esp_mac.h>

#include "config.h"
#include "weight_data.h"
#include "hx711_reader.h"
#include "espnow_handler.h"
#include "master_election.h"
#include "web_server.h"

// Globale Objekte ───────────────────────────────────────────────────────────
static HX711Reader      hx711_reader;
static EspNowHandler    espnow_handler;
static MasterElection   election(espnow_handler);
static RadlastWebServer web_server;

// Knotenstatus-Tabelle (nur auf dem Master vollständig befüllt)
static NodeState nodes[NUM_NODES];
static int       node_count = 0;

// Eigene MAC-Adresse
static MacAddress own_mac;

// Eigene Rad-Position (aus GPIO-Schaltern bestimmt)
static WheelPosition own_position = WheelPosition::UNKNOWN;

// Zeitstempel der letzten Gewichtsmessung/-sendung
static uint32_t last_weight_send_ms = 0;
static uint32_t last_master_announce_ms = 0;
static uint32_t last_position_scan_ms = 0;
static uint32_t next_position_claim_seq = 1;

// Zeitstempel des letzten Serial-Logging-Ausdrucks
static uint32_t last_log_ms = 0;
static constexpr uint32_t LOG_INTERVAL_MS = 1000;
static NodeRole applied_role = NodeRole::UNDECIDED;
static constexpr uint8_t OTA_TRIGGER_REPEAT_COUNT = 3;

struct OtaRemoteState {
    bool expected;
    bool reported;
    bool success;
};

struct OtaDistributionState {
    bool active;
    bool self_update_pending;
    uint32_t session_id;
    uint32_t started_ms;
    uint32_t last_trigger_ms;
    uint32_t self_update_due_ms;
    uint8_t pending_triggers;
    size_t firmware_size;
    OtaRemoteState remotes[5];
};

static OtaDistributionState ota_distribution = {};
static bool     slave_ota_pending = false;
static uint32_t slave_ota_session_id = 0;
static uint32_t slave_ota_start_ms = 0;

static void do_calibration_reset();
static void do_tare();
static void do_calibration_tare(WheelPosition pos);
static void do_calibration_weight(WheelPosition pos, float ref_weight_g);
static void send_own_weight_report(uint32_t now);
static bool begin_master_ota_upload(size_t size_bytes);
static bool complete_master_ota_upload(size_t size_bytes);
static void on_slave_ota_report(WheelPosition pos, bool success, uint32_t session_id);
static void update_ota(uint32_t now);
static bool has_full_online_position_set();
static void broadcast_ota_http_update(uint32_t session_id, size_t size_bytes);
static uint32_t ota_stagger_delay_ms(WheelPosition pos);
static bool run_slave_http_update(uint32_t session_id);
static bool install_firmware_from_spiffs_and_restart(const char* label);
static bool send_ota_http_report(WheelPosition pos, bool success, uint32_t session_id);
static void clear_ota_distribution();
static int position_index(WheelPosition pos);

// ── Rad-Position aus GPIO-Schaltern lesen ────────────────────────────────────
// POSITION_PIN_FRONT_REAR: LOW = Hinten, HIGH = Vorne
// POSITION_PIN_LEFT_RIGHT: LOW = Rechts, HIGH = Links
static WheelPosition read_position_from_switches() {
    bool is_rear  = (digitalRead(POSITION_PIN_FRONT_REAR) == LOW);
    bool is_right = (digitalRead(POSITION_PIN_LEFT_RIGHT) == LOW);
    return position_from_switch_state(is_rear, is_right);
}

// ── Hilfsfunktion: Index eines Knotens anhand der MAC-Adresse finden ──────────
static int find_or_insert_node(const MacAddress mac) {
    for (int i = 0; i < node_count; ++i) {
        if (mac_equal(nodes[i].sender_mac, mac)) return i;
    }
    if (node_count >= NUM_NODES) return -1;
    int idx = node_count++;
    mac_copy(nodes[idx].sender_mac, mac);
    nodes[idx].active   = true;
    nodes[idx].position = WheelPosition::UNKNOWN;
    return idx;
}

static bool update_node_position(int idx, WheelPosition pos) {
    if (idx < 0 || pos == WheelPosition::UNKNOWN) return false;
    if (nodes[idx].position == pos && nodes[idx].position_claim_seq != 0) return false;
    return update_position_claim(nodes[idx], pos, next_position_claim_seq++);
}

static void broadcast_master_announce(uint32_t now) {
    EspNowMessage msg = {};
    msg.type      = MessageType::MASTER_ANNOUNCE;
    mac_copy(msg.sender_mac, own_mac);
    msg.position  = own_position;
    msg.weight_g  = 0.0f;
    msg.timestamp = now;
    espnow_handler.broadcast(msg);
}

static void refresh_own_position(uint32_t now) {
    if (now - last_position_scan_ms < POSITION_SCAN_INTERVAL_MS) return;
    last_position_scan_ms = now;

    WheelPosition new_position = read_position_from_switches();
    if (new_position == own_position) return;

    WheelPosition old_position = own_position;
    own_position = new_position;
    int idx = find_or_insert_node(own_mac);
    if (idx >= 0) {
        update_node_position(idx, own_position);
        nodes[idx].last_seen_ms = now;
        nodes[idx].active = true;
    }

    if (election.is_done()) {
        if (election.role() == NodeRole::MASTER) {
            broadcast_master_announce(now);
            last_master_announce_ms = now;
        } else if (election.role() == NodeRole::SLAVE) {
            send_own_weight_report(now);
            last_weight_send_ms = now;
        }
    }

    Serial.printf("[Pos] Rad-Position geändert: %s -> %s\n",
                  position_label(old_position), position_label(own_position));
}

static void send_own_weight_report(uint32_t now) {
    int idx = find_or_insert_node(own_mac);
    float w = (idx >= 0) ? nodes[idx].weight_g : 0.0f;

    EspNowMessage msg = {};
    msg.type      = MessageType::WEIGHT_REPORT;
    mac_copy(msg.sender_mac, own_mac);
    msg.weight_g  = w;
    msg.timestamp = now;
    msg.position  = own_position;

    espnow_handler.broadcast(msg);
}

static void apply_role_state(uint32_t now) {
    NodeRole role = election.role();
    if (role == applied_role) return;

    if (applied_role == NodeRole::MASTER && role != NodeRole::MASTER) {
        clear_ota_distribution();
        web_server.stop();
    }

    applied_role = role;

    if (role == NodeRole::MASTER) {
        Serial.println("[Wahl] Ich bin MASTER");
        web_server.begin(nodes, NUM_NODES);
        web_server.set_tare_callback(do_tare);
        web_server.set_calibration_tare_callback(do_calibration_tare);
        web_server.set_calibration_weight_callback(do_calibration_weight);
        web_server.set_calibration_reset_callback(do_calibration_reset);
        web_server.set_firmware_upload_begin_callback(begin_master_ota_upload);
        web_server.set_firmware_upload_complete_callback(complete_master_ota_upload);
        web_server.set_firmware_report_callback(on_slave_ota_report);

        int idx = find_or_insert_node(own_mac);
        if (idx >= 0) nodes[idx].active = true;

        broadcast_master_announce(now);
        last_master_announce_ms = now;
    } else if (role == NodeRole::SLAVE) {
        Serial.println("[Wahl] Ich bin SLAVE");
    }
}

// ── Kalibrierung komplett zurücksetzen ────────────────────────────────────────
static void do_calibration_reset() {
    hx711_reader.reset_calibration(HX711_CALIBRATION_FACTOR);
}

// ── Tara-Befehl: eigenen Sensor nullen und an alle Slaves senden ──────────────
static void do_tare() {
    hx711_reader.tare();

    EspNowMessage msg = {};
    msg.type      = MessageType::TARE_COMMAND;
    mac_copy(msg.sender_mac, own_mac);
    msg.weight_g  = 0.0f;
    msg.timestamp = millis();
    espnow_handler.broadcast(msg);
}

// ── Kalibrierung Tara: Nullpunkt für eine bestimmte Position setzen ───────────
static void do_calibration_tare(WheelPosition pos) {
    // Eigene Position: lokal taren und dauerhaft speichern
    if (pos == own_position) {
        hx711_reader.tare();
    }
    // Befehl per Broadcast an alle Slaves senden
    EspNowMessage msg = {};
    msg.type      = MessageType::CALIBRATION_TARE;
    mac_copy(msg.sender_mac, own_mac);
    msg.position  = pos;
    msg.weight_g  = 0.0f;
    msg.timestamp = millis();
    espnow_handler.broadcast(msg);
}

// ── Kalibrierung Gewicht: Kalibrierungsfaktor berechnen und speichern ─────────
static void do_calibration_weight(WheelPosition pos, float ref_weight_g) {
    // Eigene Position: Rohwert lesen, Faktor berechnen und dauerhaft speichern
    if (pos == own_position && ref_weight_g > 0.0f) {
        float raw = hx711_reader.get_raw_value();
        if (raw != 0.0f) {
            float factor = raw / ref_weight_g;
            hx711_reader.set_calibration_factor(factor);
            Serial.printf("[Kal] raw=%.0f  ref=%.1fg  factor=%.4f\n", raw, ref_weight_g, factor);
        } else {
            Serial.println("[Kal] FEHLER: Rohwert=0 — Sensor nicht bereit oder kein Signal");
        }
    }
    // Befehl per Broadcast an alle Slaves senden (mit Referenzgewicht)
    EspNowMessage msg = {};
    msg.type      = MessageType::CALIBRATION_WEIGHT;
    mac_copy(msg.sender_mac, own_mac);
    msg.position  = pos;
    msg.weight_g  = ref_weight_g;
    msg.timestamp = millis();
    espnow_handler.broadcast(msg);
}

static int position_index(WheelPosition pos) {
    int idx = static_cast<int>(pos);
    return (idx >= 1 && idx <= 4) ? idx : -1;
}

static void clear_ota_distribution() {
    ota_distribution = {};
}

static bool has_full_online_position_set() {
    int counts[5] = {0};
    int active_count = 0;

    for (int i = 0; i < node_count; ++i) {
        if (!nodes[i].active) continue;
        int idx = position_index(nodes[i].position);
        if (idx < 0) return false;
        ++counts[idx];
        ++active_count;
    }

    return active_count == NUM_NODES &&
           counts[position_index(WheelPosition::VL)] == 1 &&
           counts[position_index(WheelPosition::VR)] == 1 &&
           counts[position_index(WheelPosition::HL)] == 1 &&
           counts[position_index(WheelPosition::HR)] == 1;
}

static void broadcast_ota_http_update(uint32_t session_id, size_t size_bytes) {
    EspNowMessage msg = {};
    msg.type      = MessageType::OTA_HTTP_UPDATE;
    mac_copy(msg.sender_mac, own_mac);
    msg.timestamp = session_id;
    msg.weight_g  = (float)size_bytes;
    msg.position  = own_position;
    espnow_handler.broadcast(msg);

    Serial.printf("[OTA] Verteilbefehl gesendet: session=%lu size=%u\n",
                  (unsigned long)session_id,
                  (unsigned)size_bytes);
}

static bool begin_master_ota_upload(size_t size_bytes) {
    if (election.role() != NodeRole::MASTER) return false;
    if (ota_distribution.active || ota_distribution.self_update_pending) return false;
    if (size_bytes == 0) return false;
    if (!has_full_online_position_set()) {
        Serial.println("[OTA] Upload abgelehnt: Nicht alle vier Positionen sind eindeutig online.");
        return false;
    }
    return true;
}

static bool complete_master_ota_upload(size_t size_bytes) {
    if (election.role() != NodeRole::MASTER || size_bytes == 0) return false;

    clear_ota_distribution();
    ota_distribution.active = true;
    ota_distribution.session_id = millis();
    if (ota_distribution.session_id == 0) ota_distribution.session_id = 1;
    ota_distribution.started_ms = millis();
    ota_distribution.last_trigger_ms = ota_distribution.started_ms;
    ota_distribution.pending_triggers = OTA_TRIGGER_REPEAT_COUNT;
    ota_distribution.firmware_size = size_bytes;

    int own_idx = position_index(own_position);
    for (int idx = 1; idx <= 4; ++idx) {
        ota_distribution.remotes[idx].expected = (idx != own_idx);
    }

    broadcast_ota_http_update(ota_distribution.session_id, size_bytes);
    if (ota_distribution.pending_triggers > 0) {
        --ota_distribution.pending_triggers;
    }

    Serial.println("[OTA] Firmware bereitgestellt. Slaves laden das Update jetzt vom Master.");
    return true;
}

static void on_slave_ota_report(WheelPosition pos, bool success, uint32_t session_id) {
    if (!ota_distribution.active) return;
    if (session_id != ota_distribution.session_id) return;

    int idx = position_index(pos);
    if (idx < 0 || !ota_distribution.remotes[idx].expected) return;

    ota_distribution.remotes[idx].reported = true;
    ota_distribution.remotes[idx].success  = success;

    Serial.printf("[OTA] Report von %s: %s\n",
                  position_label(pos),
                  success ? "ok" : "fehler");

    if (!success) {
        Serial.println("[OTA] Slave-Update fehlgeschlagen. Master-Update wird abgebrochen.");
        clear_ota_distribution();
    }
}

static uint32_t ota_stagger_delay_ms(WheelPosition pos) {
    switch (pos) {
        case WheelPosition::VL: return 0;
        case WheelPosition::VR: return OTA_SLAVE_STAGGER_DELAY_MS;
        case WheelPosition::HL: return OTA_SLAVE_STAGGER_DELAY_MS * 2UL;
        case WheelPosition::HR: return OTA_SLAVE_STAGGER_DELAY_MS * 3UL;
        default: return 0;
    }
}

static bool send_ota_http_report(WheelPosition pos, bool success, uint32_t session_id) {
    if (WiFi.status() != WL_CONNECTED) return false;

    String url = String(OTA_MASTER_URL) + OTA_REPORT_ROUTE +
                 "?pos=" + position_label(pos) +
                 "&result=" + (success ? "ok" : "fail") +
                 "&sid=" + String(session_id);

    WiFiClient client;
    HTTPClient http;
    if (!http.begin(client, url)) {
        return false;
    }

    int code = http.GET();
    http.end();
    return code >= 200 && code < 300;
}

static bool install_firmware_from_spiffs_and_restart(const char* label) {
    if (!SPIFFS.begin(true)) {
        Serial.println("[OTA] SPIFFS konnte fuer das lokale Update nicht initialisiert werden.");
        return false;
    }

    File file = SPIFFS.open(OTA_FIRMWARE_PATH, FILE_READ);
    if (!file) {
        Serial.println("[OTA] Firmware-Datei fehlt auf dem Master.");
        return false;
    }

    size_t size = file.size();
    if (size == 0 || !Update.begin(size)) {
        Serial.printf("[OTA] Update.begin fehlgeschlagen: error=%u\n", Update.getError());
        file.close();
        return false;
    }

    size_t written = Update.writeStream(file);
    file.close();

    if (written != size) {
        Update.abort();
        Serial.printf("[OTA] Firmware unvollstaendig geschrieben: %u/%u Bytes\n",
                      (unsigned)written,
                      (unsigned)size);
        return false;
    }

    if (!Update.end() || !Update.isFinished()) {
        Serial.printf("[OTA] Update.end fehlgeschlagen: error=%u\n", Update.getError());
        return false;
    }

    SPIFFS.remove(OTA_FIRMWARE_PATH);
    Serial.printf("[OTA] %s installiert %u Bytes. Neustart...\n", label, (unsigned)size);
    delay(250);
    ESP.restart();
    return true;
}

static bool run_slave_http_update(uint32_t session_id) {
    Serial.printf("[OTA] %s startet HTTP-Update vom Master...\n", position_label(own_position));

    WiFi.mode(WIFI_STA);
    WiFi.begin(AP_SSID, AP_PASSWORD, WIFI_CHANNEL);

    uint32_t start_ms = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start_ms) < OTA_WIFI_CONNECT_TIMEOUT_MS) {
        delay(100);
    }

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[OTA] Verbindung zum Master-Access-Point fehlgeschlagen.");
        return false;
    }

    String firmware_url = String(OTA_MASTER_URL) + OTA_FIRMWARE_ROUTE;
    WiFiClient client;
    HTTPClient http;

    if (!http.begin(client, firmware_url)) {
        Serial.println("[OTA] HTTP-Download konnte nicht initialisiert werden.");
        send_ota_http_report(own_position, false, session_id);
        WiFi.disconnect(true, true);
        return false;
    }

    int code = http.GET();
    if (code != 200) {
        Serial.printf("[OTA] Firmware-Download fehlgeschlagen: HTTP %d\n", code);
        http.end();
        send_ota_http_report(own_position, false, session_id);
        WiFi.disconnect(true, true);
        return false;
    }

    int content_length = http.getSize();
    if (content_length <= 0) {
        Serial.println("[OTA] Firmware-Groesse vom Master ist ungueltig.");
        http.end();
        send_ota_http_report(own_position, false, session_id);
        WiFi.disconnect(true, true);
        return false;
    }

    if (!Update.begin((size_t)content_length)) {
        Serial.printf("[OTA] Update.begin fehlgeschlagen: error=%u\n", Update.getError());
        http.end();
        send_ota_http_report(own_position, false, session_id);
        WiFi.disconnect(true, true);
        return false;
    }

    size_t written = Update.writeStream(*http.getStreamPtr());
    http.end();

    bool success = (written == (size_t)content_length) && Update.end() && Update.isFinished();
    if (!success) {
        Update.abort();
        Serial.printf("[OTA] Slave-Update fehlgeschlagen: error=%u\n", Update.getError());
        send_ota_http_report(own_position, false, session_id);
        WiFi.disconnect(true, true);
        return false;
    }

    send_ota_http_report(own_position, true, session_id);
    Serial.println("[OTA] Slave-Update erfolgreich. Neustart...");
    delay(250);
    ESP.restart();
    return true;
}

static void update_ota(uint32_t now) {
    if (election.role() == NodeRole::MASTER) {
        if (!ota_distribution.active) return;

        if (ota_distribution.pending_triggers > 0 &&
            now - ota_distribution.last_trigger_ms >= 1000UL) {
            broadcast_ota_http_update(ota_distribution.session_id, ota_distribution.firmware_size);
            ota_distribution.last_trigger_ms = now;
            --ota_distribution.pending_triggers;
        }

        bool all_reported = true;
        for (int idx = 1; idx <= 4; ++idx) {
            if (ota_distribution.remotes[idx].expected && !ota_distribution.remotes[idx].reported) {
                all_reported = false;
                break;
            }
        }

        if (!ota_distribution.self_update_pending && all_reported) {
            ota_distribution.self_update_pending = true;
            ota_distribution.self_update_due_ms = now + OTA_SELF_UPDATE_DELAY_MS;
            Serial.println("[OTA] Alle Slaves fertig. Master installiert sich selbst.");
        }

        if (!ota_distribution.self_update_pending &&
            now - ota_distribution.started_ms >= OTA_REMOTE_REPORT_TIMEOUT_MS) {
            Serial.println("[OTA] Timeout beim Warten auf Slave-Updates. Master bleibt auf der alten Firmware.");
            clear_ota_distribution();
            return;
        }

        if (ota_distribution.self_update_pending && now >= ota_distribution.self_update_due_ms) {
            if (!install_firmware_from_spiffs_and_restart("Master")) {
                clear_ota_distribution();
            }
        }
        return;
    }

    if (election.role() == NodeRole::SLAVE && slave_ota_pending && now >= slave_ota_start_ms) {
        uint32_t session_id = slave_ota_session_id;
        slave_ota_pending = false;
        if (!run_slave_http_update(session_id)) {
            Serial.println("[OTA] Slave-Update konnte nicht abgeschlossen werden.");
        }
    }
}

// ── ESP-NOW-Empfangs-Callback ─────────────────────────────────────────────────
static void on_message_received(const EspNowMessage& msg) {
    switch (msg.type) {
        case MessageType::CANDIDATE:
            election.on_candidate_received(msg);
            break;

        case MessageType::MASTER_ANNOUNCE:
            election.on_master_announce_received(msg);
            break;

        case MessageType::WEIGHT_REPORT: {
            int idx = find_or_insert_node(msg.sender_mac);
            if (idx >= 0) {
                nodes[idx].weight_g     = msg.weight_g;
                nodes[idx].last_seen_ms = millis();
                nodes[idx].active       = true;
                if (msg.position != WheelPosition::UNKNOWN) {
                    update_node_position(idx, msg.position);
                }
            }
            break;
        }

        case MessageType::TARE_COMMAND:
            hx711_reader.tare();
            break;

        case MessageType::CALIBRATION_TARE:
            // Nur taren, wenn die Nachricht für diese Position bestimmt ist
            if (msg.position == own_position) {
                hx711_reader.tare();
            }
            break;

        case MessageType::CALIBRATION_WEIGHT:
            // Kalibrierungsfaktor berechnen und dauerhaft speichern, wenn
            // die Nachricht für diese Position bestimmt ist
            if (msg.position == own_position && msg.weight_g > 0.0f) {
                float raw = hx711_reader.get_raw_value();
                if (raw != 0.0f) {
                    float factor = raw / msg.weight_g;
                    hx711_reader.set_calibration_factor(factor);
                    Serial.printf("[Kal] raw=%.0f  ref=%.1fg  factor=%.4f\n", raw, msg.weight_g, factor);
                }
            }
            break;

        case MessageType::OTA_HTTP_UPDATE:
            if (election.role() != NodeRole::MASTER) {
                slave_ota_pending = true;
                slave_ota_session_id = msg.timestamp;
                slave_ota_start_ms = millis() + ota_stagger_delay_ms(own_position);
                Serial.printf("[OTA] HTTP-Update angefordert. Start in %lu ms.\n",
                              (unsigned long)(slave_ota_start_ms - millis()));
            }
            break;

        default:
            break;
    }
}

// ── setup() ───────────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    Serial.println("[Radlastwaage] Start...");

    // Eigene MAC-Adresse direkt aus eFuse lesen (kein WiFi-Start nötig)
    uint8_t mac_buf[6];
    esp_read_mac(mac_buf, ESP_MAC_WIFI_STA);
    mac_copy(own_mac, mac_buf);

    Serial.printf("[MAC] %02X:%02X:%02X:%02X:%02X:%02X\n",
        own_mac[0], own_mac[1], own_mac[2],
        own_mac[3], own_mac[4], own_mac[5]);

    // Positions-Schalter konfigurieren und eigene Rad-Position lesen
    pinMode(POSITION_PIN_FRONT_REAR, INPUT_PULLUP);
    pinMode(POSITION_PIN_LEFT_RIGHT, INPUT_PULLUP);
    own_position = read_position_from_switches();
    Serial.printf("[Pos] Rad-Position: %s\n", position_label(own_position));

    // Eigenen Knoten als erstes Element eintragen
    {
        int idx = find_or_insert_node(own_mac);
        if (idx >= 0) update_node_position(idx, own_position);
    }

    // ESP-NOW starten
    if (!espnow_handler.begin(own_mac)) {
        Serial.println("[ESP-NOW] Initialisierung fehlgeschlagen!");
        while (true) delay(1000);
    }
    espnow_handler.set_receive_callback(on_message_received);

    // HX711 initialisieren
    hx711_reader.begin();
    Serial.println("[HX711] Initialisiert, tare läuft...");

    // Master-Wahl starten
    election.begin(own_mac, millis());
    Serial.printf("[Wahl] Discovery-Fenster: %lu ms\n", DISCOVERY_WINDOW_MS);
}

// ── loop() ────────────────────────────────────────────────────────────────────
void loop() {
    uint32_t now = millis();

    refresh_own_position(now);

    // ── Wahl abschließen ───────────────────────────────────────────────────
    if (!election.is_done()) {
        election.update(now);
        apply_role_state(now);
        espnow_handler.update();
        return;  // Während der Wahl nichts anderes tun
    }

    apply_role_state(now);
    update_ota(now);

    // ── Gewicht messen und eigenen Knotenstand aktualisieren ───────────────
    if (hx711_reader.is_ready()) {
        float w = hx711_reader.read_weight_g();
        int idx = find_or_insert_node(own_mac);
        if (idx >= 0) {
            nodes[idx].weight_g     = w;
            nodes[idx].last_seen_ms = now;
            nodes[idx].active       = true;
        }
    }

    // ── Slave: Gewicht an Master senden ───────────────────────────────────
    if (election.role() == NodeRole::SLAVE) {
        if (now - last_weight_send_ms >= WEIGHT_REPORT_INTERVAL_MS) {
            last_weight_send_ms = now;
            send_own_weight_report(now);
        }
    }

    // ── Master: Offline-Knoten markieren und Web-Server bedienen ─────────
    if (election.role() == NodeRole::MASTER) {
        if (now - last_master_announce_ms >= MASTER_ANNOUNCE_INTERVAL_MS) {
            broadcast_master_announce(now);
            last_master_announce_ms = now;
        }
        for (int i = 0; i < node_count; ++i) {
            if (!mac_equal(nodes[i].sender_mac, own_mac)) {
                if (now - nodes[i].last_seen_ms > NODE_TIMEOUT_MS) {
                    nodes[i].active = false;
                }
            }
        }
        web_server.handle_client();
    }

    espnow_handler.update();

    // ── Serial-Logging ─────────────────────────────────────────────────────
    if (now - last_log_ms >= LOG_INTERVAL_MS) {
        last_log_ms = now;

        // Kurz warten (max. 200 ms) um sicher zu sein ob der Sensor wirklich antwortet.
        // Bei 10 SPS kommt alle 100 ms ein Sample — 200 ms Timeout reicht.
        bool ready = hx711_reader.is_ready();
        if (!ready) {
            uint32_t t0 = millis();
            while (!hx711_reader.is_ready() && (millis() - t0) < 200) { yield(); }
            ready = hx711_reader.is_ready();
        }

        if (ready) {
            int own_idx = find_or_insert_node(own_mac);
            float own_w = (own_idx >= 0) ? nodes[own_idx].weight_g : 0.0f;
            Serial.printf("[HX711] bereit  ADC=%ld  nachTara=%+.0f  Gewicht=%+.2fg\n",
                hx711_reader.get_last_raw_adc(),
                hx711_reader.get_last_raw_value(),
                own_w);
        } else {
            Serial.println("[HX711] KEIN SIGNAL — Verkabelung prüfen! (DOUT=GPIO4, SCK=GPIO5)");
        }

        if (election.role() == NodeRole::MASTER) {
            Serial.printf("[W]   VL=%+7.1fg  VR=%+7.1fg  HL=%+7.1fg  HR=%+7.1fg  Ges=%+8.1fg\n",
                weight_for_position(nodes, node_count, WheelPosition::VL),
                weight_for_position(nodes, node_count, WheelPosition::VR),
                weight_for_position(nodes, node_count, WheelPosition::HL),
                weight_for_position(nodes, node_count, WheelPosition::HR),
                total_weight_g(nodes, node_count));
        } else {
            int idx = find_or_insert_node(own_mac);
            float w = (idx >= 0) ? nodes[idx].weight_g : 0.0f;
            Serial.printf("[W]   %s=%+7.1fg\n", position_label(own_position), w);
        }
    }
}
#endif // !NATIVE_TEST
