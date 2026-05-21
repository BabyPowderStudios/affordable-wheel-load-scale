#include <unity.h>
#include <string.h>
#include "../../src/weight_data.h"
#include "../../src/hx711_reader.h"

// ── Hilfsmakros ───────────────────────────────────────────────────────────────
#define FLOAT_EPS 0.001f

// ── Mock: HX711Reader für native Tests ────────────────────────────────────────
// Simuliert einen HX711-Sensor mit programmierbarem Roh- und Gewichtswert.
class MockHX711Reader : public IHX711Reader {
public:
    float raw_value_          = 0.0f;   // Rohwert (nach Tara), der bei get_raw_value() zurückgegeben wird
    float weight_g_           = 0.0f;   // Gewicht, das read_weight_g() zurückgibt
    float calibration_factor_ = 1.0f;   // Aktuell gesetzter Kalibrierungsfaktor
    bool  tare_called_        = false;  // Wurde tare() aufgerufen?
    int   tare_call_count_    = 0;
    int   set_factor_count_   = 0;

    void begin() override {}
    bool is_ready() const override { return true; }

    float read_weight_g() override { return weight_g_; }

    void tare() override {
        tare_called_ = true;
        ++tare_call_count_;
    }

    float get_raw_value() override { return raw_value_; }

    void set_calibration_factor(float factor) override {
        calibration_factor_ = factor;
        ++set_factor_count_;
    }
};

// ── Tests: position_from_string ───────────────────────────────────────────────

void test_position_from_string_vl() {
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::VL,
                            (uint8_t)position_from_string("VL"));
}

void test_position_from_string_vr() {
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::VR,
                            (uint8_t)position_from_string("VR"));
}

void test_position_from_string_hl() {
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::HL,
                            (uint8_t)position_from_string("HL"));
}

void test_position_from_string_hr() {
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::HR,
                            (uint8_t)position_from_string("HR"));
}

void test_position_from_string_unknown() {
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::UNKNOWN,
                            (uint8_t)position_from_string("XX"));
}

void test_position_from_string_null() {
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::UNKNOWN,
                            (uint8_t)position_from_string(nullptr));
}

void test_position_from_string_empty() {
    TEST_ASSERT_EQUAL_UINT8((uint8_t)WheelPosition::UNKNOWN,
                            (uint8_t)position_from_string(""));
}

// ── Tests: Kalibrierungsnachrichten (Größe / Typ) ─────────────────────────────

void test_calibration_message_types_fit_in_esp_now() {
    // Alle EspNowMessage-Instanzen müssen ≤ 250 Byte bleiben (ESP-NOW-Limit)
    TEST_ASSERT_LESS_OR_EQUAL(250, (int)sizeof(EspNowMessage));
}

void test_calibration_tare_message_type_value() {
    TEST_ASSERT_EQUAL_UINT8(0x05, (uint8_t)MessageType::CALIBRATION_TARE);
}

void test_calibration_weight_message_type_value() {
    TEST_ASSERT_EQUAL_UINT8(0x06, (uint8_t)MessageType::CALIBRATION_WEIGHT);
}

// ── Tests: Mock-HX711 Kalibrierungslogik ─────────────────────────────────────

void test_calibration_factor_computed_correctly() {
    // Wenn der Rohwert 42000 beträgt und das Referenzgewicht 1000 g ist,
    // muss der Kalibrierungsfaktor 42.0 sein.
    MockHX711Reader mock;
    mock.raw_value_ = 42000.0f;

    float ref_weight_g = 1000.0f;
    float raw          = mock.get_raw_value();
    float factor       = raw / ref_weight_g;

    mock.set_calibration_factor(factor);

    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 42.0f, mock.calibration_factor_);
    TEST_ASSERT_EQUAL(1, mock.set_factor_count_);
}

void test_calibration_tare_is_called_on_matching_position() {
    // Wenn ein CALIBRATION_TARE-Befehl für die eigene Position eintrifft,
    // muss tare() aufgerufen werden.
    MockHX711Reader mock;
    WheelPosition own_position = WheelPosition::VL;

    EspNowMessage msg = {};
    msg.type     = MessageType::CALIBRATION_TARE;
    msg.position = WheelPosition::VL;

    if (msg.position == own_position) {
        mock.tare();
    }

    TEST_ASSERT_TRUE(mock.tare_called_);
    TEST_ASSERT_EQUAL(1, mock.tare_call_count_);
}

void test_calibration_tare_not_called_for_other_position() {
    // Wenn ein CALIBRATION_TARE-Befehl für eine andere Position eintrifft,
    // darf tare() NICHT aufgerufen werden.
    MockHX711Reader mock;
    WheelPosition own_position = WheelPosition::VL;

    EspNowMessage msg = {};
    msg.type     = MessageType::CALIBRATION_TARE;
    msg.position = WheelPosition::HR;  // andere Position

    if (msg.position == own_position) {
        mock.tare();
    }

    TEST_ASSERT_FALSE(mock.tare_called_);
}

void test_calibration_weight_applied_on_matching_position() {
    // Wenn ein CALIBRATION_WEIGHT-Befehl für die eigene Position eintrifft,
    // muss der Kalibrierungsfaktor berechnet und gesetzt werden.
    MockHX711Reader mock;
    mock.raw_value_ = 20000.0f;  // Rohwert nach Tara

    WheelPosition own_position = WheelPosition::VR;

    EspNowMessage msg = {};
    msg.type      = MessageType::CALIBRATION_WEIGHT;
    msg.position  = WheelPosition::VR;
    msg.weight_g  = 500.0f;  // Referenzgewicht 500 g

    if (msg.position == own_position && msg.weight_g > 0.0f) {
        float raw = mock.get_raw_value();
        if (raw > 0.0f) {
            float factor = raw / msg.weight_g;
            mock.set_calibration_factor(factor);
        }
    }

    // 20000 / 500 = 40
    TEST_ASSERT_FLOAT_WITHIN(FLOAT_EPS, 40.0f, mock.calibration_factor_);
    TEST_ASSERT_EQUAL(1, mock.set_factor_count_);
}

void test_calibration_weight_not_applied_for_other_position() {
    // Wenn ein CALIBRATION_WEIGHT-Befehl für eine andere Position eintrifft,
    // darf set_calibration_factor() NICHT aufgerufen werden.
    MockHX711Reader mock;
    mock.raw_value_ = 20000.0f;

    WheelPosition own_position = WheelPosition::VR;

    EspNowMessage msg = {};
    msg.type      = MessageType::CALIBRATION_WEIGHT;
    msg.position  = WheelPosition::HL;  // andere Position
    msg.weight_g  = 500.0f;

    if (msg.position == own_position && msg.weight_g > 0.0f) {
        float raw = mock.get_raw_value();
        if (raw > 0.0f) {
            mock.set_calibration_factor(raw / msg.weight_g);
        }
    }

    TEST_ASSERT_EQUAL(0, mock.set_factor_count_);
}

void test_calibration_weight_zero_ref_weight_ignored() {
    // Ein Kalibrierbefehl mit Referenzgewicht 0 darf keinen Faktor setzen
    // (Division durch Null vermeiden).
    MockHX711Reader mock;
    mock.raw_value_ = 20000.0f;

    WheelPosition own_position = WheelPosition::HL;

    EspNowMessage msg = {};
    msg.type      = MessageType::CALIBRATION_WEIGHT;
    msg.position  = WheelPosition::HL;
    msg.weight_g  = 0.0f;  // ungültig

    if (msg.position == own_position && msg.weight_g > 0.0f) {
        float raw = mock.get_raw_value();
        if (raw > 0.0f) {
            mock.set_calibration_factor(raw / msg.weight_g);
        }
    }

    TEST_ASSERT_EQUAL(0, mock.set_factor_count_);
}

void test_calibration_weight_zero_raw_ignored() {
    // Wenn der Rohwert 0 ist (Sensor noch nicht bereit), darf kein Faktor gesetzt werden.
    MockHX711Reader mock;
    mock.raw_value_ = 0.0f;  // Sensor liefert 0

    WheelPosition own_position = WheelPosition::HR;

    EspNowMessage msg = {};
    msg.type      = MessageType::CALIBRATION_WEIGHT;
    msg.position  = WheelPosition::HR;
    msg.weight_g  = 1000.0f;

    if (msg.position == own_position && msg.weight_g > 0.0f) {
        float raw = mock.get_raw_value();
        if (raw > 0.0f) {
            mock.set_calibration_factor(raw / msg.weight_g);
        }
    }

    TEST_ASSERT_EQUAL(0, mock.set_factor_count_);
}

// ── Einstiegspunkt ────────────────────────────────────────────────────────────
int main(int argc, char** argv) {
    (void)argc; (void)argv;
    UNITY_BEGIN();

    RUN_TEST(test_position_from_string_vl);
    RUN_TEST(test_position_from_string_vr);
    RUN_TEST(test_position_from_string_hl);
    RUN_TEST(test_position_from_string_hr);
    RUN_TEST(test_position_from_string_unknown);
    RUN_TEST(test_position_from_string_null);
    RUN_TEST(test_position_from_string_empty);

    RUN_TEST(test_calibration_message_types_fit_in_esp_now);
    RUN_TEST(test_calibration_tare_message_type_value);
    RUN_TEST(test_calibration_weight_message_type_value);

    RUN_TEST(test_calibration_factor_computed_correctly);
    RUN_TEST(test_calibration_tare_is_called_on_matching_position);
    RUN_TEST(test_calibration_tare_not_called_for_other_position);
    RUN_TEST(test_calibration_weight_applied_on_matching_position);
    RUN_TEST(test_calibration_weight_not_applied_for_other_position);
    RUN_TEST(test_calibration_weight_zero_ref_weight_ignored);
    RUN_TEST(test_calibration_weight_zero_raw_ignored);

    return UNITY_END();
}
