#include <unity.h>
#include <string.h>
#include "../../src/weight_data.h"
#include "../../src/web_server.h"

// ── Hilfsfunktion ─────────────────────────────────────────────────────────────
static bool html_contains(const char* html, const char* needle) {
    return strstr(html, needle) != nullptr;
}

// Erstellt 4 Knoten mit festen Positionen und optionalem Aktivstatus
static void make_nodes_with_positions(NodeState nodes[4],
                                      bool vl_active, float vl_g,
                                      bool vr_active, float vr_g,
                                      bool hr_active, float hr_g,
                                      bool hl_active, float hl_g) {
    nodes[0].active   = vl_active; nodes[0].weight_g = vl_g; nodes[0].position = WheelPosition::VL;
    nodes[1].active   = vr_active; nodes[1].weight_g = vr_g; nodes[1].position = WheelPosition::VR;
    nodes[2].active   = hr_active; nodes[2].weight_g = hr_g; nodes[2].position = WheelPosition::HR;
    nodes[3].active   = hl_active; nodes[3].weight_g = hl_g; nodes[3].position = WheelPosition::HL;
}

static void set_claim_sequences(NodeState nodes[], int count) {
    for (int i = 0; i < count; ++i) {
        nodes[i].position_claim_seq = (uint32_t)(i + 1);
    }
}

// ── Tests ─────────────────────────────────────────────────────────────────────

void test_html_contains_title() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    int len = build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_GREATER_THAN(0, len);
    TEST_ASSERT_TRUE(html_contains(buf, "Radlastwaage"));
    TEST_ASSERT_TRUE(html_contains(buf, "BabyPowderStudios"));
}

void test_html_contains_branding_without_hostname_ui() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf, "https://babypowderstudios.com"));
    TEST_ASSERT_TRUE(html_contains(buf, "data:image/webp;base64,"));
    TEST_ASSERT_TRUE(html_contains(buf, "Details für dein Auto."));
    TEST_ASSERT_FALSE(html_contains(buf, "babypowderstudios.local"));
    TEST_ASSERT_FALSE(html_contains(buf, "Wheel load scale"));
}

void test_html_has_about_footer() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf, "Über dieses Projekt"));
    TEST_ASSERT_TRUE(html_contains(buf, "Diese Radlastwaage visualisiert Rad-, Achs- und Kreuzlasten direkt am Fahrzeug"));
    TEST_ASSERT_FALSE(html_contains(buf, "Sie folgt derselben Idee wie BabyPowderStudios"));
    TEST_ASSERT_TRUE(html_contains(buf, "Maximale Passion - Minimaler Preis."));
}

void test_html_has_collapsed_calibration_panel() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf, "<details class=\"cal-panel\">"));
    TEST_ASSERT_TRUE(html_contains(buf, "Eingeklappt, damit Tara und Kalibrierung nicht versehentlich ausgelöst werden."));
    TEST_ASSERT_FALSE(html_contains(buf, "<details class=\"cal-panel\" open>"));
}

void test_html_moves_global_tare_into_calibration_panel() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf, "href=\"/tare\" class=\"btn-tare\""));
    TEST_ASSERT_FALSE(html_contains(buf, "tare-wrap"));
}

void test_html_uses_full_content_width() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf, ".car-layout{display:grid;grid-template-columns:1fr 180px 1fr;grid-template-rows:1fr 1fr;gap:14px;width:100%"));
    TEST_ASSERT_TRUE(html_contains(buf, ".stats{width:100%"));
}

void test_html_shows_active_wheel_weight() {
    NodeState nodes[4];
    make_nodes_with_positions(nodes,
        true,  50000.0f,  // VL = 50 kg
        false, 0.0f,
        false, 0.0f,
        false, 0.0f);

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 4);

    // 50000 g = 50.0 kg
    TEST_ASSERT_TRUE(html_contains(buf, "50.0"));
}

void test_html_shows_offline_for_inactive_node() {
    NodeState nodes[4];
    make_nodes_with_positions(nodes,
        true,  10000.0f,
        false, 0.0f,
        false, 0.0f,
        false, 0.0f);

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 4);

    TEST_ASSERT_TRUE(html_contains(buf, "offline"));
}

void test_html_prefers_latest_position_claim_for_duplicate_position() {
    NodeState nodes[4];
    make_nodes_with_positions(nodes,
        false, 0.0f,
        true, 20000.0f,
        false, 0.0f,
        false, 0.0f);
    set_claim_sequences(nodes, 4);

    nodes[0].active = true;
    nodes[0].position = WheelPosition::VR;
    nodes[0].weight_g = 50000.0f;
    nodes[0].position_claim_seq = 1;
    nodes[1].position_claim_seq = 2;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 4);

    TEST_ASSERT_TRUE(html_contains(buf, "id=\"w-vr\" class=\"weight\">20.0"));
    TEST_ASSERT_FALSE(html_contains(buf, "id=\"w-vr\" class=\"weight\">50.0"));
}

void test_html_shows_total_weight() {
    NodeState nodes[4];
    make_nodes_with_positions(nodes,
        true, 100000.0f,  // VL = 100 kg
        true, 200000.0f,  // VR = 200 kg
        true, 300000.0f,  // HR = 300 kg
        true, 400000.0f); // HL = 400 kg

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 4);

    // Gesamtgewicht = 1000.0 kg
    TEST_ASSERT_TRUE(html_contains(buf, "1000.0"));
}

void test_html_total_ignores_inactive() {
    NodeState nodes[4];
    make_nodes_with_positions(nodes,
        true,  50000.0f,   // VL = 50 kg aktiv
        false, 999999.0f,  // VR ignoriert
        true,  50000.0f,   // HR = 50 kg aktiv
        false, 999999.0f); // HL ignoriert

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 4);

    // Gesamtgewicht = 100.0 kg
    TEST_ASSERT_TRUE(html_contains(buf, "100.0"));
    // Ignorierte Gewichte dürfen nicht erscheinen
    TEST_ASSERT_FALSE(html_contains(buf, "999.9"));
}

void test_html_zero_nodes_no_crash() {
    char buf[HTML_BUFFER_SIZE];
    int len = build_html(buf, HTML_BUFFER_SIZE, nullptr, 0);
    TEST_ASSERT_GREATER_THAN(0, len);
}

void test_html_has_live_polling_script() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf, "requestData('/data?ts=' + Date.now()"));
    TEST_ASSERT_TRUE(html_contains(buf, "new XMLHttpRequest()"));
    TEST_ASSERT_TRUE(html_contains(buf, "setInterval(tick,1000)"));
}

void test_html_output_fits_buffer_and_keeps_script_tail() {
    NodeState nodes[4];
    make_nodes_with_positions(nodes,
        true, 100000.0f,
        true, 200000.0f,
        true, 300000.0f,
        true, 400000.0f);

    char buf[HTML_BUFFER_SIZE];
    int len = build_html(buf, HTML_BUFFER_SIZE, nodes, 4);

    TEST_ASSERT_TRUE(len < HTML_BUFFER_SIZE);
    TEST_ASSERT_TRUE(html_contains(buf, "window.setInterval(tick, 1000);"));
    TEST_ASSERT_TRUE(html_contains(buf, "</script></body></html>"));
}

void test_html_keeps_wheel_positions_fixed_on_small_screens() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf, "grid-template-areas:'vl vr' 'total total' 'hl hr'"));
    TEST_ASSERT_TRUE(html_contains(buf, "#c-vl{grid-area:vl}#c-vr{grid-area:vr}#c-hl{grid-area:hl}#c-hr{grid-area:hr}"));
}

void test_html_mobile_layout_keeps_total_in_center_row() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf, ".center-box{grid-area:total;grid-column:1/3;grid-row:2;justify-self:stretch;width:100%;min-height:150px}"));
}

void test_html_mobile_media_query_keeps_valid_wheel_grid_css() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf,
        "@media(max-width:780px){body{padding:18px 12px 32px}.drawer-toggle{top:12px;right:12px}.hero{padding:72px 20px 20px}.hero-text-wrap{max-width:none}.car-layout{grid-template-columns:1fr 1fr;grid-template-areas:'vl vr' 'total total' 'hl hr';grid-template-rows:auto auto auto}"));
    TEST_ASSERT_FALSE(html_contains(buf, "}.#c-vl"));
    TEST_ASSERT_FALSE(html_contains(buf, "}..car-layout"));
}

void test_html_has_mobile_powder_easter_egg() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf, "powder-storm"));
    TEST_ASSERT_TRUE(html_contains(buf, "powder-puff"));
    TEST_ASSERT_TRUE(html_contains(buf, "devicemotion"));
    TEST_ASSERT_TRUE(html_contains(buf, "DeviceMotionEvent.requestPermission"));
    TEST_ASSERT_TRUE(html_contains(buf, "powder-fall"));
}

void test_html_has_language_drawer_and_client_side_translations() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf, "id=\"menu-toggle\""));
    TEST_ASSERT_TRUE(html_contains(buf, "class=\"side-drawer\""));
    TEST_ASSERT_TRUE(html_contains(buf, "data-locale=\"en\""));
    TEST_ASSERT_TRUE(html_contains(buf, "radlast-locale"));
    TEST_ASSERT_TRUE(html_contains(buf, "applyTranslations(locale)"));
    TEST_ASSERT_TRUE(html_contains(buf, "Choose the language for this view."));
    TEST_ASSERT_TRUE(html_contains(buf, "Menü öffnen"));
    TEST_ASSERT_FALSE(html_contains(buf, "Menue oeffnen"));
}

void test_html_has_live_data_targets() {
    NodeState nodes[4];
    make_nodes_with_positions(nodes,
        true, 1000.0f,
        true, 2000.0f,
        true, 3000.0f,
        true, 4000.0f);

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 4);

    TEST_ASSERT_TRUE(html_contains(buf, "id=\"c-vl\""));
    TEST_ASSERT_TRUE(html_contains(buf, "id=\"c-vr\""));
    TEST_ASSERT_TRUE(html_contains(buf, "id=\"c-hl\""));
    TEST_ASSERT_TRUE(html_contains(buf, "id=\"c-hr\""));
    TEST_ASSERT_TRUE(html_contains(buf, "id=\"w-total\""));
    TEST_ASSERT_TRUE(html_contains(buf, "id=\"w-front\""));
    TEST_ASSERT_TRUE(html_contains(buf, "id=\"w-rear\""));
}

void test_html_zero_total_shows_zero_percentages() {
    NodeState nodes[4];
    make_nodes_with_positions(nodes,
        false, 0.0f,
        false, 0.0f,
        false, 0.0f,
        false, 0.0f);

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 4);

    TEST_ASSERT_TRUE(html_contains(buf, "0.0 %"));
    TEST_ASSERT_FALSE(html_contains(buf, "nan"));
    TEST_ASSERT_FALSE(html_contains(buf, "inf"));
}

void test_html_position_labels() {
    NodeState nodes[4];
    make_nodes_with_positions(nodes,
        true, 0.0f,
        true, 0.0f,
        true, 0.0f,
        true, 0.0f);

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 4);

    TEST_ASSERT_TRUE(html_contains(buf, "VL"));
    TEST_ASSERT_TRUE(html_contains(buf, "VR"));
    TEST_ASSERT_TRUE(html_contains(buf, "HR"));
    TEST_ASSERT_TRUE(html_contains(buf, "HL"));
}

void test_html_shows_axle_values() {
    NodeState nodes[4];
    make_nodes_with_positions(nodes,
        true, 300000.0f,  // VL = 300 kg
        true, 200000.0f,  // VR = 200 kg
        true, 150000.0f,  // HR = 150 kg
        true, 350000.0f); // HL = 350 kg

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 4);

    // Vorderachse VL+VR = 500.0 kg
    TEST_ASSERT_TRUE(html_contains(buf, "500.0"));
    // Hinterachse HL+HR = 500.0 kg
    // (both appear as "500.0" which is already checked)

    // Kreuzwert VL+HR = 450.0 kg
    TEST_ASSERT_TRUE(html_contains(buf, "450.0"));
    // Kreuzwert VR+HL = 550.0 kg
    TEST_ASSERT_TRUE(html_contains(buf, "550.0"));
}

void test_html_shows_axle_percentages() {
    NodeState nodes[4];
    make_nodes_with_positions(nodes,
        true, 300000.0f,  // VL = 300 kg  -> Vorderachse = 600 kg = 60%
        true, 300000.0f,  // VR = 300 kg
        true, 200000.0f,  // HR = 200 kg  -> Hinterachse = 400 kg = 40%
        true, 200000.0f); // HL = 200 kg

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 4);

    // 60% Vorderachse
    TEST_ASSERT_TRUE(html_contains(buf, "60.0"));
    // 40% Hinterachse
    TEST_ASSERT_TRUE(html_contains(buf, "40.0"));
}

void test_html_has_tare_button() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf, "/tare"));
    TEST_ASSERT_TRUE(html_contains(buf, "Nullpunkt"));
}

void test_html_has_calibration_section() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    // Kalibrierungsabschnitt vorhanden
    TEST_ASSERT_TRUE(html_contains(buf, "Kalibrierung"));
    TEST_ASSERT_TRUE(html_contains(buf, "/calibrate/tare"));
    TEST_ASSERT_TRUE(html_contains(buf, "/calibrate/weight"));
    TEST_ASSERT_TRUE(html_contains(buf, "/calibrate/reset"));
}

void test_html_has_firmware_upload_section() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    TEST_ASSERT_TRUE(html_contains(buf, "Firmware-Update"));
    TEST_ASSERT_TRUE(html_contains(buf, "id=\"ota-upload-form\""));
    TEST_ASSERT_TRUE(html_contains(buf, "action=\"/ota/upload\""));
    TEST_ASSERT_TRUE(html_contains(buf, "name=\"firmware\""));
    TEST_ASSERT_TRUE(html_contains(buf, "type=\"file\""));
}

void test_html_calibration_has_all_positions() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    // Kalibrierungslinks für alle vier Positionen vorhanden
    TEST_ASSERT_TRUE(html_contains(buf, "pos=VL"));
    TEST_ASSERT_TRUE(html_contains(buf, "pos=VR"));
    TEST_ASSERT_TRUE(html_contains(buf, "pos=HL"));
    TEST_ASSERT_TRUE(html_contains(buf, "pos=HR"));
}

void test_html_calibration_has_weight_input() {
    NodeState nodes[1];
    nodes[0].active   = false;
    nodes[0].weight_g = 0.0f;
    nodes[0].position = WheelPosition::UNKNOWN;

    char buf[HTML_BUFFER_SIZE];
    build_html(buf, HTML_BUFFER_SIZE, nodes, 1);

    // Gewichtseingabefeld vorhanden
    TEST_ASSERT_TRUE(html_contains(buf, "type=\"number\""));
    TEST_ASSERT_TRUE(html_contains(buf, "name=\"weight\""));
}

void test_html_fits_in_buffer() {
    NodeState nodes[4];
    make_nodes_with_positions(nodes,
        true, 350000.0f,
        true, 320000.0f,
        true, 280000.0f,
        true, 300000.0f);

    char buf[HTML_BUFFER_SIZE];
    int len = build_html(buf, HTML_BUFFER_SIZE, nodes, 4);

    // HTML muss in den Puffer passen (mit Sicherheitsabstand)
    TEST_ASSERT_LESS_THAN(HTML_BUFFER_SIZE - 1, len);
    TEST_ASSERT_GREATER_THAN(0, len);
}

// ── Einstiegspunkt ────────────────────────────────────────────────────────────
int main(int argc, char** argv) {
    (void)argc; (void)argv;
    UNITY_BEGIN();

    RUN_TEST(test_html_contains_title);
    RUN_TEST(test_html_contains_branding_without_hostname_ui);
    RUN_TEST(test_html_has_about_footer);
    RUN_TEST(test_html_has_collapsed_calibration_panel);
    RUN_TEST(test_html_moves_global_tare_into_calibration_panel);
    RUN_TEST(test_html_uses_full_content_width);
    RUN_TEST(test_html_shows_active_wheel_weight);
    RUN_TEST(test_html_shows_offline_for_inactive_node);
    RUN_TEST(test_html_prefers_latest_position_claim_for_duplicate_position);
    RUN_TEST(test_html_shows_total_weight);
    RUN_TEST(test_html_total_ignores_inactive);
    RUN_TEST(test_html_zero_nodes_no_crash);
    RUN_TEST(test_html_has_live_polling_script);
    RUN_TEST(test_html_output_fits_buffer_and_keeps_script_tail);
    RUN_TEST(test_html_keeps_wheel_positions_fixed_on_small_screens);
    RUN_TEST(test_html_mobile_layout_keeps_total_in_center_row);
    RUN_TEST(test_html_mobile_media_query_keeps_valid_wheel_grid_css);
    RUN_TEST(test_html_has_mobile_powder_easter_egg);
    RUN_TEST(test_html_has_language_drawer_and_client_side_translations);
    RUN_TEST(test_html_has_live_data_targets);
    RUN_TEST(test_html_zero_total_shows_zero_percentages);
    RUN_TEST(test_html_position_labels);
    RUN_TEST(test_html_shows_axle_values);
    RUN_TEST(test_html_shows_axle_percentages);
    RUN_TEST(test_html_has_tare_button);
    RUN_TEST(test_html_has_calibration_section);
    RUN_TEST(test_html_has_firmware_upload_section);
    RUN_TEST(test_html_calibration_has_all_positions);
    RUN_TEST(test_html_calibration_has_weight_input);
    RUN_TEST(test_html_fits_in_buffer);

    return UNITY_END();
}
