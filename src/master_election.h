#pragma once

#include "weight_data.h"
#include "espnow_handler.h"
#include "config.h"
#include <stdint.h>

// ── Master-Wahl ───────────────────────────────────────────────────────────────
// Algorithmus:
//  1. Jeder Knoten sendet per Broadcast seine eigene MAC-Adresse als CANDIDATE.
//  2. Während des DISCOVERY_WINDOW_MS-Fensters werden eingehende CANDIDATE-
//     Nachrichten gesammelt.
//  3. Nach Ablauf des Fensters gewinnt der Knoten mit der höchsten MAC-Adresse
//     (lexikographisch). Dieser wird zum Master, alle anderen sind Slaves.
//  4. Ein gewählter Master sendet zusätzlich periodische MASTER_ANNOUNCE-
//     Nachrichten, damit später gestartete Knoten ihn sofort übernehmen können.

class MasterElection {
public:
    explicit MasterElection(IEspNowHandler& espnow)
        : espnow_(espnow),
          role_(NodeRole::UNDECIDED),
          election_started_(false),
          election_done_(false),
          election_start_ms_(0) {
        mac_clear(own_mac_);
        mac_clear(best_candidate_);
    }

    // Setzt die eigene MAC-Adresse und startet die Wahl.
    void begin(const MacAddress own_mac, uint32_t current_ms);

    // Muss regelmäßig aufgerufen werden (in loop()).
    // Gibt true zurück, wenn die Wahl abgeschlossen ist.
    bool update(uint32_t current_ms);

    // Verarbeitet eine eingehende CANDIDATE-Nachricht.
    void on_candidate_received(const EspNowMessage& msg);

    // Übernimmt einen laufenden Master oder löst bei Konflikten auf einen höheren Master um.
    void on_master_announce_received(const EspNowMessage& msg);

    NodeRole role() const { return role_; }
    bool     is_done() const { return election_done_; }

    // Gibt die MAC-Adresse des gewählten Masters zurück.
    const MacAddress& master_mac() const { return best_candidate_; }

private:
    IEspNowHandler& espnow_;
    NodeRole        role_;
    bool            election_started_;
    bool            election_done_;
    uint32_t        election_start_ms_;

    MacAddress own_mac_;
    MacAddress best_candidate_;

    void finalize_election();
    void adopt_master(const MacAddress master_mac);
};
