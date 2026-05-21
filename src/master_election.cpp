#include "master_election.h"
#include <string.h>

void MasterElection::begin(const MacAddress own_mac, uint32_t current_ms) {
    mac_copy(own_mac_, own_mac);
    mac_copy(best_candidate_, own_mac);  // Eigene MAC als erster Kandidat

    election_start_ms_ = current_ms;
    election_started_  = true;
    election_done_     = false;
    role_              = NodeRole::UNDECIDED;

    // Eigene MAC per Broadcast bekannt geben
    EspNowMessage msg = {};
    msg.type      = MessageType::CANDIDATE;
    mac_copy(msg.sender_mac, own_mac_);
    msg.weight_g  = 0.0f;
    msg.timestamp = current_ms;

    espnow_.broadcast(msg);
}

bool MasterElection::update(uint32_t current_ms) {
    if (!election_started_ || election_done_) return election_done_;

    if (current_ms - election_start_ms_ >= DISCOVERY_WINDOW_MS) {
        finalize_election();
    }

    return election_done_;
}

void MasterElection::on_candidate_received(const EspNowMessage& msg) {
    if (election_done_) return;
    if (msg.type != MessageType::CANDIDATE) return;

    // Höhere MAC-Adresse gewinnt
    if (mac_greater(msg.sender_mac, best_candidate_)) {
        mac_copy(best_candidate_, msg.sender_mac);
    }
}

void MasterElection::on_master_announce_received(const EspNowMessage& msg) {
    if (msg.type != MessageType::MASTER_ANNOUNCE) return;

    if (!election_done_) {
        adopt_master(msg.sender_mac);
        return;
    }

    if (role_ == NodeRole::MASTER) {
        if (mac_greater(msg.sender_mac, own_mac_)) {
            adopt_master(msg.sender_mac);
        }
        return;
    }

    if (!mac_equal(best_candidate_, msg.sender_mac) &&
        mac_greater(msg.sender_mac, best_candidate_)) {
        adopt_master(msg.sender_mac);
    }
}

void MasterElection::finalize_election() {
    election_done_ = true;

    if (mac_equal(best_candidate_, own_mac_)) {
        role_ = NodeRole::MASTER;
    } else {
        role_ = NodeRole::SLAVE;
    }
}

void MasterElection::adopt_master(const MacAddress master_mac) {
    mac_copy(best_candidate_, master_mac);
    election_started_ = true;
    election_done_ = true;
    role_ = mac_equal(best_candidate_, own_mac_) ? NodeRole::MASTER : NodeRole::SLAVE;
}
