#pragma once

#include "weight_data.h"
#include "config.h"
#include <stdint.h>

// ── Rollen-Zustand ────────────────────────────────────────────────────────────
enum class NodeRole {
    UNDECIDED,
    MASTER,
    SLAVE,
};

// ── Vorwärtsdeklaration: Callback-Typ für empfangene Gewichtsdaten ────────────
// Wird vom Master registriert um eingehende Slave-Gewichte zu speichern.
typedef void (*WeightReceivedCallback)(const EspNowMessage& msg);

// ── ESP-NOW-Handler-Interface (für Testbarkeit) ───────────────────────────────
class IEspNowHandler {
public:
    virtual ~IEspNowHandler() = default;

    // Initialisiert ESP-NOW und registriert Callbacks.
    virtual bool begin(const MacAddress own_mac) = 0;

    // Sendet eine Nachricht per Broadcast.
    virtual bool broadcast(const EspNowMessage& msg) = 0;

    // Sendet eine Nachricht an eine bestimmte MAC-Adresse.
    virtual bool send(const MacAddress target_mac, const EspNowMessage& msg) = 0;

    // Muss regelmäßig aufgerufen werden (Empfang verarbeiten).
    virtual void update() = 0;

    // Registriert einen Callback, der bei eingehenden Nachrichten aufgerufen wird.
    virtual void set_receive_callback(WeightReceivedCallback cb) = 0;
};

#ifndef NATIVE_TEST
#include <esp_now.h>
#include <WiFi.h>

// Maximale Anzahl gleichzeitig bekannter Peers
#define MAX_PEERS NUM_NODES

// Konkrete ESP-NOW-Implementierung für den ESP32
class EspNowHandler : public IEspNowHandler {
public:
    EspNowHandler() : receive_cb_(nullptr) {
        memset(own_mac_, 0, sizeof(own_mac_));
        peer_count_ = 0;
    }

    bool begin(const MacAddress own_mac) override;
    bool broadcast(const EspNowMessage& msg) override;
    bool send(const MacAddress target_mac, const EspNowMessage& msg) override;
    void update() override;
    void set_receive_callback(WeightReceivedCallback cb) override {
        receive_cb_ = cb;
    }

    // Statischer Empfangs-Callback (wird von ESP-NOW aufgerufen)
    static void on_data_recv(const esp_now_recv_info_t* recv_info, const uint8_t* data, int len);

    // Singleton-Referenz für den statischen Callback
    static EspNowHandler* instance;

private:
    bool add_peer_if_new(const MacAddress mac);
    bool is_broadcast_peer_registered_;

    MacAddress own_mac_;
    MacAddress peers_[MAX_PEERS];
    int        peer_count_;
    WeightReceivedCallback receive_cb_;
};
#endif // !NATIVE_TEST
