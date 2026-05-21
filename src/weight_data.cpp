#include "weight_data.h"

float total_weight_g(const NodeState nodes[], int count) {
    float total = 0.0f;
    for (int i = 0; i < count; ++i) {
        if (nodes[i].active) {
            total += nodes[i].weight_g;
        }
    }
    return total;
}

const NodeState* primary_node_for_position(const NodeState nodes[], int count, WheelPosition pos) {
    const NodeState* selected = nullptr;
    for (int i = 0; i < count; ++i) {
        if (!nodes[i].active || nodes[i].position != pos) continue;

        if (!selected) {
            selected = &nodes[i];
            continue;
        }

        if (selected->position_claim_seq == 0) {
            selected = &nodes[i];
            continue;
        }

        if (nodes[i].position_claim_seq != 0 &&
            nodes[i].position_claim_seq > selected->position_claim_seq) {
            selected = &nodes[i];
        }
    }
    return selected;
}

float weight_for_position(const NodeState nodes[], int count, WheelPosition pos) {
    const NodeState* node = primary_node_for_position(nodes, count, pos);
    return node ? node->weight_g : 0.0f;
}

const char* position_label(WheelPosition pos) {
    switch (pos) {
        case WheelPosition::VL: return "VL";
        case WheelPosition::VR: return "VR";
        case WheelPosition::HR: return "HR";
        case WheelPosition::HL: return "HL";
        default:                return "?";
    }
}

WheelPosition position_from_string(const char* str) {
    if (!str) return WheelPosition::UNKNOWN;
    if (str[0] == 'V' && str[1] == 'L' && str[2] == '\0') return WheelPosition::VL;
    if (str[0] == 'V' && str[1] == 'R' && str[2] == '\0') return WheelPosition::VR;
    if (str[0] == 'H' && str[1] == 'R' && str[2] == '\0') return WheelPosition::HR;
    if (str[0] == 'H' && str[1] == 'L' && str[2] == '\0') return WheelPosition::HL;
    return WheelPosition::UNKNOWN;
}
