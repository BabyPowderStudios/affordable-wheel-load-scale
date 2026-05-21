#pragma once

#include "weight_data.h"
#include <stdint.h>

// ── HTML-Seiten-Generator ─────────────────────────────────────────────────────
// Erzeugt eine einfache HTML-Seite, die die Gewichte aller Knoten zeigt.
// Die Funktion ist absichtlich platform-unabhängig gehalten, damit sie
// in nativen Unit-Tests geprüft werden kann.

// Puffergröße für die generierte HTML-Seite
#define HTML_BUFFER_SIZE 65536

// Befüllt `buf` (maximal `buf_size` Bytes) mit der HTML-Seite.
// Gibt die Anzahl der geschriebenen Bytes zurück.
int build_html(char* buf,
               int   buf_size,
               const NodeState nodes[],
               int   node_count);

#ifndef NATIVE_TEST
#include <WebServer.h>
#include <FS.h>
#include <SPIFFS.h>
#include "config.h"

// Konkrete Web-Server-Implementierung für den ESP32 (Master-Rolle)
class RadlastWebServer {
public:
    RadlastWebServer()
        : server_(WEB_SERVER_PORT), nodes_(nullptr), node_count_(0),
          running_(false),
          tare_callback_(nullptr),
          calibration_tare_callback_(nullptr),
          calibration_weight_callback_(nullptr),
                    calibration_reset_callback_(nullptr),
                    firmware_upload_begin_callback_(nullptr),
                    firmware_upload_complete_callback_(nullptr),
                    firmware_report_callback_(nullptr),
                    spiffs_ready_(false),
                    ota_upload_allowed_(false),
                    ota_upload_failed_(false),
                    ota_response_code_(200),
                    ota_upload_received_(0) {
                ota_response_message_[0] = '\0';
        }

    // Initialisiert den WiFi-AP und startet den HTTP-Server.
    void begin(const NodeState* nodes, int node_count);

    // Stoppt Access Point, mDNS und HTTP-Server.
    void stop();

    // Muss in jedem Loop-Durchlauf aufgerufen werden.
    void handle_client();

    // Aktualisiert den Zeiger auf das Knotenarray (kein Kopieren nötig).
    void set_nodes(const NodeState* nodes, int count) {
        nodes_      = nodes;
        node_count_ = count;
    }

    // Setzt den Callback, der beim Tara-Befehl über /tare aufgerufen wird.
    void set_tare_callback(void (*cb)()) { tare_callback_ = cb; }

    // Setzt den Callback für /calibrate/tare?pos=XX (Nullpunkt für eine Position setzen).
    void set_calibration_tare_callback(void (*cb)(WheelPosition)) {
        calibration_tare_callback_ = cb;
    }

    // Setzt den Callback für /calibrate/weight?pos=XX&weight=YY (Kalibriergewicht für eine Position).
    void set_calibration_weight_callback(void (*cb)(WheelPosition, float)) {
        calibration_weight_callback_ = cb;
    }

    // Setzt den Callback für /calibrate/reset (alle Kalibrierungsdaten löschen).
    void set_calibration_reset_callback(void (*cb)()) {
        calibration_reset_callback_ = cb;
    }

    void set_firmware_upload_begin_callback(bool (*cb)(size_t size_bytes)) {
        firmware_upload_begin_callback_ = cb;
    }

    void set_firmware_upload_complete_callback(bool (*cb)(size_t size_bytes)) {
        firmware_upload_complete_callback_ = cb;
    }

    void set_firmware_report_callback(void (*cb)(WheelPosition pos, bool success, uint32_t session_id)) {
        firmware_report_callback_ = cb;
    }

private:
    WebServer   server_;
    const NodeState* nodes_;
    int         node_count_;
    bool        running_;
    void (*tare_callback_)();
    void (*calibration_tare_callback_)(WheelPosition pos);
    void (*calibration_weight_callback_)(WheelPosition pos, float weight_g);
    void (*calibration_reset_callback_)();
    bool (*firmware_upload_begin_callback_)(size_t size_bytes);
    bool (*firmware_upload_complete_callback_)(size_t size_bytes);
    void (*firmware_report_callback_)(WheelPosition pos, bool success, uint32_t session_id);
    bool        spiffs_ready_;
    bool        ota_upload_allowed_;
    bool        ota_upload_failed_;
    int         ota_response_code_;
    size_t      ota_upload_received_;
    char        ota_response_message_[160];
    File        ota_upload_file_;

    // Im globalen Segment (BSS), nicht auf dem Stack — verhindert Stack-Overflow
    // beim Aufbau der HTML-Seite im loopTask.
    char        html_buf_[HTML_BUFFER_SIZE];

    void on_root();
    void on_data();
    void on_tare();
    void on_calibrate_tare();
    void on_calibrate_weight();
    void on_calibrate_reset();
    void on_ota_upload();
    void on_ota_upload_data();
    void on_ota_firmware();
    void on_ota_report();
    void on_not_found();
    int active_node_count() const;
    void set_ota_response(int code, const char* message);

    // statischer Wrapper, damit lambdas nicht benötigt werden
    static RadlastWebServer* instance_;
    static void handle_root_static()             { if (instance_) instance_->on_root(); }
    static void handle_data_static()             { if (instance_) instance_->on_data(); }
    static void handle_tare_static()             { if (instance_) instance_->on_tare(); }
    static void handle_calibrate_tare_static()   { if (instance_) instance_->on_calibrate_tare(); }
    static void handle_calibrate_weight_static() { if (instance_) instance_->on_calibrate_weight(); }
    static void handle_calibrate_reset_static()  { if (instance_) instance_->on_calibrate_reset(); }
    static void handle_ota_upload_static()       { if (instance_) instance_->on_ota_upload(); }
    static void handle_ota_upload_data_static()  { if (instance_) instance_->on_ota_upload_data(); }
    static void handle_ota_firmware_static()     { if (instance_) instance_->on_ota_firmware(); }
    static void handle_ota_report_static()       { if (instance_) instance_->on_ota_report(); }
    static void handle_404_static()              { if (instance_) instance_->on_not_found(); }
};
#endif // !NATIVE_TEST
