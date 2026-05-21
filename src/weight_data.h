#pragma once

#include <stdint.h>
#include <string.h>

// ── Maximale Anzahl Knoten ────────────────────────────────────────────────────
#ifndef NUM_NODES
#define NUM_NODES 4
#endif

// ── Rad-Positionen ────────────────────────────────────────────────────────────
// VL = Vorne Links (front-left), VR = Vorne Rechts (front-right),
// HR = Hinten Rechts (rear-right), HL = Hinten Links (rear-left)
enum class WheelPosition : uint8_t {
    UNKNOWN = 0x00,
    VL      = 0x01,  // Vorne Links  (front-left)
    VR      = 0x02,  // Vorne Rechts (front-right)
    HR      = 0x03,  // Hinten Rechts (rear-right)
    HL      = 0x04,  // Hinten Links  (rear-left)
};

// ── MAC-Adresse (6 Byte) ──────────────────────────────────────────────────────
typedef uint8_t MacAddress[6];

// ── Nachrichtentypen für ESP-NOW ──────────────────────────────────────────────
enum class MessageType : uint8_t {
    CANDIDATE          = 0x01,  // Master-Wahl: Knoten meldet sich als Kandidat
    WEIGHT_REPORT      = 0x02,  // Slave sendet gemessenes Gewicht an Master
    ACK                = 0x03,  // Bestätigung (optional, nicht zwingend ausgewertet)
    TARE_COMMAND       = 0x04,  // Master befiehlt allen Knoten, den Nullpunkt neu zu setzen
    CALIBRATION_TARE   = 0x05,  // Master befiehlt einem Knoten (per Position), den Nullpunkt zu setzen und zu speichern
    CALIBRATION_WEIGHT = 0x06,  // Master sendet das Referenzgewicht für die Kalibrierung (weight_g = Referenzgewicht in Gramm)
    MASTER_ANNOUNCE    = 0x07,  // Laufender Heartbeat des aktuellen Masters für später startende Knoten
    OTA_HTTP_UPDATE    = 0x08,  // Master fordert alle Slaves auf, die hochgeladene Firmware per HTTP vom Master zu laden
};

// ── Nachrichtenstruktur (max. 250 Byte per ESP-NOW) ───────────────────────────
// Alle Felder sind packed, damit keine Alignment-Lücken entstehen.
#pragma pack(push, 1)

struct EspNowMessage {
    MessageType  type;
    MacAddress   sender_mac;
    float        weight_g;     // Gemessenes Gewicht in Gramm
    uint32_t     timestamp;    // Millisekunden seit Systemstart des Senders
    WheelPosition position;   // Rad-Position des Senders
};

#pragma pack(pop)

// ── Zustand eines einzelnen Knotens (gespeichert auf dem Master) ──────────────
struct NodeState {
    MacAddress    sender_mac;
    float         weight_g;
    uint32_t      last_seen_ms;  // Zeitstempel des letzten empfangenen Pakets
    uint32_t      position_claim_seq;  // Reihenfolge, in der diese Position beansprucht wurde
    bool          active;
    WheelPosition position;      // Rad-Position dieses Knotens

    NodeState() : weight_g(0.0f), last_seen_ms(0), position_claim_seq(0),
                  active(false), position(WheelPosition::UNKNOWN) {
        memset(sender_mac, 0, sizeof(sender_mac));
    }
};

// ── Hilfsfunktionen für MAC-Adressen ─────────────────────────────────────────

// Vergleicht zwei MAC-Adressen; gibt true zurück wenn sie gleich sind.
inline bool mac_equal(const MacAddress a, const MacAddress b) {
    return memcmp(a, b, 6) == 0;
}

// Gibt true zurück wenn a > b (lexikographisch).
inline bool mac_greater(const MacAddress a, const MacAddress b) {
    return memcmp(a, b, 6) > 0;
}

// Setzt eine MAC-Adresse auf 0.
inline void mac_clear(MacAddress mac) {
    memset(mac, 0, 6);
}

// Kopiert eine MAC-Adresse.
inline void mac_copy(MacAddress dst, const MacAddress src) {
    memcpy(dst, src, 6);
}

// Gibt die Gesamtsumme aller aktiven Knoten zurück (in Gramm).
float total_weight_g(const NodeState nodes[], int count);

// Gibt das Gewicht eines Knotens mit der angegebenen Position zurück (0 wenn nicht aktiv/nicht gefunden).
float weight_for_position(const NodeState nodes[], int count, WheelPosition pos);

// Liefert den primären aktiven Knoten für eine Position.
// Bei Doppelbelegung gewinnt die Waage, die diese Position zuletzt beansprucht hat.
const NodeState* primary_node_for_position(const NodeState nodes[], int count, WheelPosition pos);

// Gibt den Label-String für eine WheelPosition zurück (z.B. "VL").
const char* position_label(WheelPosition pos);

// Wandelt einen Positions-String (z.B. "VL") in einen WheelPosition-Wert um.
WheelPosition position_from_string(const char* str);

// Ermittelt die Rad-Position anhand des Schalter-Zustands.
// is_rear:  true wenn der Vorne/Hinten-Schalter Hinten anzeigt (Schalter geschlossen, Pin LOW)
// is_right: true wenn der Links/Rechts-Schalter Rechts anzeigt (Schalter geschlossen, Pin LOW)
inline WheelPosition position_from_switch_state(bool is_rear, bool is_right) {
    if (!is_rear && !is_right) return WheelPosition::VL;
    if (!is_rear &&  is_right) return WheelPosition::VR;
    if ( is_rear && !is_right) return WheelPosition::HL;
    return WheelPosition::HR;
}

// Aktualisiert die Positions-Claim-Reihenfolge, wenn ein Knoten eine neue Position übernimmt.
inline bool update_position_claim(NodeState& node, WheelPosition pos, uint32_t claim_seq) {
    if (pos == WheelPosition::UNKNOWN) {
        if (node.position == WheelPosition::UNKNOWN) return false;
        node.position = pos;
        return true;
    }
    if (node.position == pos && node.position_claim_seq != 0) return false;
    node.position = pos;
    node.position_claim_seq = claim_seq;
    return true;
}
