#include <unity.h>
#include "../../src/weight_data.h"

// ── Hilfsmakros ───────────────────────────────────────────────────────────────
#define FLOAT_EPS 0.001f

// ── Tests ─────────────────────────────────────────────────────────────────────

static NodeState make_node(WheelPosition position, bool active, float weight_g, uint32_t claim_seq = 0) {
    NodeState node;
    node.position = position;
    node.active = active;
    node.weight_g = weight_g;
    node.position_claim_seq = claim_seq;
    return node;
}

void test_mac_equal_same() {
    MacAddress a = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
    MacAddress b = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
    TEST_ASSERT_TRUE(mac_equal(a, b));
}

void test_mac_equal_different() {
    MacAddress a = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
    MacAddress b = {0x11, 0x22, 0x33, 0x44, 0x55, 0x77};
    TEST_ASSERT_FALSE(mac_equal(a, b));
}

void test_mac_greater_true() {
    MacAddress a = {0x00, 0x00, 0x00, 0x00, 0x00, 0xFF};
    MacAddress b = {0x00, 0x00, 0x00, 0x00, 0x00, 0x0F};
    TEST_ASSERT_TRUE(mac_greater(a, b));
}

void test_mac_greater_false() {
    MacAddress a = {0x00, 0x00, 0x00, 0x00, 0x00, 0x0F};
    MacAddress b = {0x00, 0x00, 0x00, 0x00, 0x00, 0xFF};
    TEST_ASSERT_FALSE(mac_greater(a, b));
}

void test_mac_greater_equal() {
    MacAddress a = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
    MacAddress b = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
    TEST_ASSERT_FALSE(mac_greater(a, b));
}

void test_mac_clear() {
    MacAddress mac = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
    mac_clear(mac);
    MacAddress zero = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    TEST_ASSERT_TRUE(mac_equal(mac, zero));
}

void test_mac_copy() {
    MacAddress src = {0xDE, 0xAD, 0xBE, 0xEF, 0x00, 0x01};
    MacAddress dst = {};
    mac_copy(dst, src);
    TEST_ASSERT_TRUE(mac_equal(dst, src));
}

void test_total_weight_all_active() {
    NodeState nodes[4];
    nodes[0].active = true;  nodes[0].weight_g = 1000.0f;
    nodes[1].active = true;  nodes[1].weight_g = 2000.0f;
    nodes[2].active = true;  nodes[2].weight_g = 3000.0f;
    nodes[3].active = true;  nodes[3].weight_g = 4000.0f;

    float total = total_weight_g(nodes, 4);
    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 10000.0f, total);
}

void test_total_weight_some_inactive() {
    NodeState nodes[4];
    nodes[0].active = true;  nodes[0].weight_g = 1500.0f;
    nodes[1].active = false; nodes[1].weight_g = 9999.0f;  // ignoriert
    nodes[2].active = true;  nodes[2].weight_g = 2500.0f;
    nodes[3].active = false; nodes[3].weight_g = 9999.0f;  // ignoriert

    float total = total_weight_g(nodes, 4);
    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 4000.0f, total);
}

void test_total_weight_all_inactive() {
    NodeState nodes[4];
    for (int i = 0; i < 4; ++i) {
        nodes[i].active   = false;
        nodes[i].weight_g = 9999.0f;
    }
    float total = total_weight_g(nodes, 4);
    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 0.0f, total);
}

void test_total_weight_empty() {
    NodeState nodes[1];
    nodes[0].active = false;
    float total = total_weight_g(nodes, 0);
    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 0.0f, total);
}

void test_espnow_message_size() {
    // Sicherstellen, dass die Nachrichtenstruktur ≤ 250 Byte (ESP-NOW-Limit)
    TEST_ASSERT_LESS_OR_EQUAL(250, (int)sizeof(EspNowMessage));
}

void test_node_state_default_inactive() {
    NodeState n;
    TEST_ASSERT_FALSE(n.active);
    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 0.0f, n.weight_g);
}

void test_node_state_default_values_are_clean() {
    NodeState n;
    MacAddress zero = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    TEST_ASSERT_TRUE(mac_equal(n.sender_mac, zero));
    TEST_ASSERT_EQUAL_UINT32(0, n.last_seen_ms);
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::UNKNOWN, (uint8_t)n.position);
}

void test_weight_for_position_returns_matching_active_weight() {
    NodeState nodes[4] = {
        make_node(WheelPosition::VL, true, 1234.0f),
        make_node(WheelPosition::VR, true, 2345.0f),
        make_node(WheelPosition::HL, false, 3456.0f),
        make_node(WheelPosition::HR, true, 4567.0f),
    };

    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 2345.0f, weight_for_position(nodes, 4, WheelPosition::VR));
    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 4567.0f, weight_for_position(nodes, 4, WheelPosition::HR));
}

void test_weight_for_position_ignores_inactive_and_missing_nodes() {
    NodeState nodes[3] = {
        make_node(WheelPosition::VL, false, 9999.0f),
        make_node(WheelPosition::VR, true, 2222.0f),
        make_node(WheelPosition::HL, true, 3333.0f),
    };

    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 0.0f, weight_for_position(nodes, 3, WheelPosition::VL));
    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 0.0f, weight_for_position(nodes, 3, WheelPosition::HR));
}

void test_weight_for_position_returns_first_active_match_without_claims() {
    NodeState nodes[3] = {
        make_node(WheelPosition::VL, true, 1000.0f),
        make_node(WheelPosition::VL, true, 2000.0f),
        make_node(WheelPosition::VR, true, 3000.0f),
    };

    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 1000.0f, weight_for_position(nodes, 3, WheelPosition::VL));
}

void test_weight_for_position_prefers_latest_position_claim() {
    NodeState nodes[3] = {
        make_node(WheelPosition::VR, true, 4500.0f, 5),
        make_node(WheelPosition::VR, true, 1500.0f, 2),
        make_node(WheelPosition::HL, true, 3000.0f, 1),
    };

    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 4500.0f, weight_for_position(nodes, 3, WheelPosition::VR));
}

void test_primary_node_for_position_ignores_inactive_earlier_claim() {
    NodeState nodes[3] = {
        make_node(WheelPosition::HR, false, 9000.0f, 1),
        make_node(WheelPosition::HR, true, 4200.0f, 2),
        make_node(WheelPosition::VL, true, 1200.0f, 3),
    };

    const NodeState* primary = primary_node_for_position(nodes, 3, WheelPosition::HR);
    TEST_ASSERT_NOT_NULL(primary);
    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 4200.0f, primary->weight_g);
}

void test_update_position_claim_sets_claim_on_new_position() {
    NodeState node;

    TEST_ASSERT_TRUE(update_position_claim(node, WheelPosition::HL, 7));
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::HL, (uint8_t)node.position);
    TEST_ASSERT_EQUAL_UINT32(7, node.position_claim_seq);
}

void test_update_position_claim_keeps_existing_claim_for_same_position() {
    NodeState node = make_node(WheelPosition::VR, true, 0.0f, 4);

    TEST_ASSERT_FALSE(update_position_claim(node, WheelPosition::VR, 9));
    TEST_ASSERT_EQUAL_UINT32(4, node.position_claim_seq);
}

void test_update_position_claim_reassigns_claim_when_position_changes() {
    NodeState node = make_node(WheelPosition::VL, true, 0.0f, 3);

    TEST_ASSERT_TRUE(update_position_claim(node, WheelPosition::HR, 8));
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::HR, (uint8_t)node.position);
    TEST_ASSERT_EQUAL_UINT32(8, node.position_claim_seq);
}

void test_position_label_known_positions() {
    TEST_ASSERT_EQUAL_STRING("VL", position_label(WheelPosition::VL));
    TEST_ASSERT_EQUAL_STRING("VR", position_label(WheelPosition::VR));
    TEST_ASSERT_EQUAL_STRING("HL", position_label(WheelPosition::HL));
    TEST_ASSERT_EQUAL_STRING("HR", position_label(WheelPosition::HR));
}

void test_position_label_unknown_position() {
    TEST_ASSERT_EQUAL_STRING("?", position_label(WheelPosition::UNKNOWN));
}

void test_position_from_string_requires_exact_match() {
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::UNKNOWN,
                            (uint8_t)position_from_string("vl"));
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::UNKNOWN,
                            (uint8_t)position_from_string("VL "));
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::UNKNOWN,
                            (uint8_t)position_from_string("HRX"));
}

void test_position_from_switches_vl() {
    // Nicht-Hinten, Nicht-Rechts → VL (Vorne Links)
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::VL,
                            (uint8_t)position_from_switch_state(false, false));
}

void test_position_from_switches_vr() {
    // Nicht-Hinten, Rechts → VR (Vorne Rechts)
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::VR,
                            (uint8_t)position_from_switch_state(false, true));
}

void test_position_from_switches_hl() {
    // Hinten, Nicht-Rechts → HL (Hinten Links)
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::HL,
                            (uint8_t)position_from_switch_state(true, false));
}

void test_position_from_switches_hr() {
    // Hinten, Rechts → HR (Hinten Rechts)
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::HR,
                            (uint8_t)position_from_switch_state(true, true));
}

// ── Einstiegspunkt ────────────────────────────────────────────────────────────
int main(int argc, char** argv) {
    (void)argc; (void)argv;
    UNITY_BEGIN();

    RUN_TEST(test_mac_equal_same);
    RUN_TEST(test_mac_equal_different);
    RUN_TEST(test_mac_greater_true);
    RUN_TEST(test_mac_greater_false);
    RUN_TEST(test_mac_greater_equal);
    RUN_TEST(test_mac_clear);
    RUN_TEST(test_mac_copy);
    RUN_TEST(test_total_weight_all_active);
    RUN_TEST(test_total_weight_some_inactive);
    RUN_TEST(test_total_weight_all_inactive);
    RUN_TEST(test_total_weight_empty);
    RUN_TEST(test_espnow_message_size);
    RUN_TEST(test_node_state_default_inactive);
    RUN_TEST(test_node_state_default_values_are_clean);
    RUN_TEST(test_weight_for_position_returns_matching_active_weight);
    RUN_TEST(test_weight_for_position_ignores_inactive_and_missing_nodes);
    RUN_TEST(test_weight_for_position_returns_first_active_match_without_claims);
    RUN_TEST(test_weight_for_position_prefers_latest_position_claim);
    RUN_TEST(test_primary_node_for_position_ignores_inactive_earlier_claim);
    RUN_TEST(test_update_position_claim_sets_claim_on_new_position);
    RUN_TEST(test_update_position_claim_keeps_existing_claim_for_same_position);
    RUN_TEST(test_update_position_claim_reassigns_claim_when_position_changes);
    RUN_TEST(test_position_label_known_positions);
    RUN_TEST(test_position_label_unknown_position);
    RUN_TEST(test_position_from_string_requires_exact_match);
    RUN_TEST(test_position_from_switches_vl);
    RUN_TEST(test_position_from_switches_vr);
    RUN_TEST(test_position_from_switches_hl);
    RUN_TEST(test_position_from_switches_hr);

    return UNITY_END();
}
