#ifndef NATIVE_TEST
#include "espnow_handler.h"
#include <esp_now.h>
#include <WiFi.h>
#include <string.h>

EspNowHandler* EspNowHandler::instance = nullptr;

bool EspNowHandler::begin(const MacAddress own_mac) {
    mac_copy(own_mac_, own_mac);
    instance = this;
    is_broadcast_peer_registered_ = false;

    // WiFi im Station-Modus starten (erforderlich für ESP-NOW)
    WiFi.mode(WIFI_STA);

    if (esp_now_init() != ESP_OK) {
        return false;
    }

    esp_now_register_recv_cb(on_data_recv);

    // Broadcast-Peer registrieren
    const uint8_t broadcast_mac[6] = ESPNOW_BROADCAST_MAC;
    esp_now_peer_info_t peer_info = {};
    memcpy(peer_info.peer_addr, broadcast_mac, 6);
    peer_info.channel = WIFI_CHANNEL;
    peer_info.encrypt = false;

    if (esp_now_add_peer(&peer_info) == ESP_OK) {
        is_broadcast_peer_registered_ = true;
    }

    return true;
}

bool EspNowHandler::broadcast(const EspNowMessage& msg) {
    const uint8_t broadcast_mac[6] = ESPNOW_BROADCAST_MAC;
    esp_err_t result = esp_now_send(
        broadcast_mac,
        reinterpret_cast<const uint8_t*>(&msg),
        sizeof(msg));
    return result == ESP_OK;
}

bool EspNowHandler::send(const MacAddress target_mac, const EspNowMessage& msg) {
    add_peer_if_new(target_mac);
    esp_err_t result = esp_now_send(
        target_mac,
        reinterpret_cast<const uint8_t*>(&msg),
        sizeof(msg));
    return result == ESP_OK;
}

void EspNowHandler::update() {
    // ESP-NOW ist interrupt-gesteuert; kein aktives Polling nötig.
    // Dieser Hook bleibt für zukünftige Erweiterungen offen.
}

void EspNowHandler::on_data_recv(const esp_now_recv_info_t* recv_info, const uint8_t* data, int len) {
    if (!instance) return;
    if (len != static_cast<int>(sizeof(EspNowMessage))) return;

    EspNowMessage msg;
    memcpy(&msg, data, sizeof(EspNowMessage));

    // Sender als Peer registrieren, falls noch nicht bekannt
    instance->add_peer_if_new(recv_info->src_addr);

    if (instance->receive_cb_) {
        instance->receive_cb_(msg);
    }
}

bool EspNowHandler::add_peer_if_new(const MacAddress mac) {
    for (int i = 0; i < peer_count_; ++i) {
        if (mac_equal(peers_[i], mac)) return true;
    }
    if (peer_count_ >= MAX_PEERS) return false;

    esp_now_peer_info_t peer_info = {};
    memcpy(peer_info.peer_addr, mac, 6);
    peer_info.channel = WIFI_CHANNEL;
    peer_info.encrypt = false;

    if (esp_now_add_peer(&peer_info) != ESP_OK) return false;

    mac_copy(peers_[peer_count_++], mac);
    return true;
}
#endif // !NATIVE_TEST
