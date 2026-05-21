#pragma once

// ── HX711-Treiber-Abstraktion ─────────────────────────────────────────────────
// Dieses Interface trennt die HX711-Hardware von der Testlogik.
// Im produktiven Code (ESP32) wird HX711Reader verwendet,
// in nativen Tests kann ein Mock eingebunden werden.

class IHX711Reader {
public:
    virtual ~IHX711Reader() = default;

    // Initialisiert den Sensor; muss einmalig beim Start aufgerufen werden.
    virtual void begin() = 0;

    // Gibt true zurück, wenn neue Daten vom HX711 verfügbar sind.
    virtual bool is_ready() const = 0;

    // Liest das aktuelle Gewicht in Gramm (Mittelwert über mehrere Messungen).
    virtual float read_weight_g() = 0;

    // Tara: Setzt den aktuellen Wert als Nullpunkt und speichert ihn dauerhaft.
    virtual void tare() = 0;

    // Liefert den Rohwert (nach Tara-Offset, vor Kalibrierungsfaktor).
    // Wird für die Kalibrierung verwendet: raw_value / referenzgewicht_g = faktor.
    virtual float get_raw_value() = 0;

    // Setzt den Kalibrierungsfaktor (Rohwert pro Gramm) und speichert ihn dauerhaft.
    virtual void set_calibration_factor(float factor) = 0;
};

#ifndef NATIVE_TEST
// Nur auf dem echten ESP32 verfügbar
#include "HX711.h"
#include "config.h"
#include <Preferences.h>

// ── NVS-Hilfsfunktionen für die Kalibrierungsdaten ────────────────────────────
// Speichert den Kalibrierungsfaktor dauerhaft im Flash (NVS).
inline void nvs_save_calibration_factor(float factor) {
    Preferences prefs;
    prefs.begin("cal", /*readOnly=*/false);
    prefs.putFloat("factor", factor);
    prefs.end();
}

// Lädt den Kalibrierungsfaktor aus dem Flash. Gibt default_val zurück, wenn noch nichts gespeichert wurde.
inline float nvs_load_calibration_factor(float default_val) {
    Preferences prefs;
    prefs.begin("cal", /*readOnly=*/false);
    float factor = prefs.getFloat("factor", default_val);
    prefs.end();
    return factor;
}

// Speichert den Tara-Offset dauerhaft im Flash (NVS).
inline void nvs_save_tare_offset(long offset) {
    Preferences prefs;
    prefs.begin("cal", /*readOnly=*/false);
    prefs.putLong("tare", offset);
    prefs.end();
}

// Lädt den Tara-Offset aus dem Flash. Gibt 0 zurück, wenn noch nichts gespeichert wurde.
inline long nvs_load_tare_offset() {
    Preferences prefs;
    prefs.begin("cal", /*readOnly=*/false);
    long offset = prefs.getLong("tare", 0L);
    prefs.end();
    return offset;
}

// Löscht alle gespeicherten Kalibrierungsdaten (Faktor + Tara-Offset).
inline void nvs_erase_calibration() {
    Preferences prefs;
    prefs.begin("cal", /*readOnly=*/false);
    prefs.clear();
    prefs.end();
}

// Konkrete Implementierung für den ESP32 mit der bogde/HX711-Bibliothek.
//
// Design-Entscheidung: Alle Methoden sind nicht-blockierend oder haben einen
// kurzen Timeout, damit der ESP32 auch ohne angeschlossenen HX711 stabil läuft.
// begin() wartet NIE auf den Sensor — er kann jederzeit angesteckt werden.
// IIR-Tiefpassfilter-Koeffizient: 0.0 = einfrieren, 1.0 = kein Filter.
// Bei 10 SPS entspricht 0.15 einer Zeitkonstante von ~600 ms.
static constexpr float FILTER_ALPHA = 0.15f;

class HX711Reader : public IHX711Reader {
public:
    HX711Reader(uint8_t dout_pin = HX711_DOUT_PIN,
                uint8_t sck_pin  = HX711_SCK_PIN,
                float   cal      = HX711_CALIBRATION_FACTOR)
        : dout_pin_(dout_pin), sck_pin_(sck_pin),
          calibration_factor_(cal), last_weight_g_(0.0f),
          last_raw_adc_(0L), last_raw_value_(0.0f),
          filter_initialized_(false) {}

    // Nicht-blockierend: nur Pins konfigurieren und NVS-Werte laden.
    // Kein Warten auf den Sensor, kein automatisches Taren.
    // Sanity-Check: offensichtlich ungültiger Faktor (|factor| < 0.01 oder > 1e7)
    // wird verworfen und durch den Compile-Zeit-Default ersetzt.
    void begin() override {
        scale_.begin(dout_pin_, sck_pin_);
        float loaded = nvs_load_calibration_factor(calibration_factor_);
        if (loaded != 0.0f && fabsf(loaded) >= 0.01f && fabsf(loaded) <= 1e7f) {
            calibration_factor_ = loaded;
        } else {
            Serial.printf("[HX711] NVS-Faktor %.6f ungültig — verwende Default %.1f\n",
                          loaded, calibration_factor_);
            nvs_erase_calibration();  // kaputten Wert löschen
        }
        scale_.set_scale(calibration_factor_);
        scale_.set_offset(nvs_load_tare_offset());
        Serial.printf("[HX711] Kalibrierungsfaktor=%.4f  Tara-Offset=%ld\n",
                      calibration_factor_, scale_.get_offset());
    }

    // Setzt Kalibrierungsfaktor und Tara-Offset auf Werkseinstellungen zurück.
    void reset_calibration(float default_factor) {
        nvs_erase_calibration();
        calibration_factor_ = default_factor;
        scale_.set_scale(calibration_factor_);
        scale_.set_offset(0L);
        last_weight_g_      = 0.0f;
        filter_initialized_ = false;
        Serial.printf("[HX711] Kalibrierung zurückgesetzt auf factor=%.1f\n", default_factor);
    }

    bool is_ready() const override {
        return scale_.is_ready();
    }

    // Ein einzelnes Sample pro Aufruf (ca. 100 ms bei 10 SPS), gefiltert per IIR.
    // Gibt den zuletzt gültigen Wert zurück wenn der Sensor gerade nicht bereit ist.
    // Cached gleichzeitig den rohen ADC-Wert für Logging-Zwecke.
    float read_weight_g() override {
        if (!scale_.is_ready()) return last_weight_g_;
        last_raw_adc_   = scale_.read();          // reiner ADC-Wert (24-bit, vor Offset)
        last_raw_value_ = (float)(last_raw_adc_ - scale_.get_offset());  // nach Tara-Offset
        float new_w     = (calibration_factor_ != 0.0f)
                          ? last_raw_value_ / calibration_factor_
                          : 0.0f;
        // IIR-Tiefpassfilter: dämpft Einzelausreißer stark
        if (!filter_initialized_) {
            last_weight_g_    = new_w;
            filter_initialized_ = true;
        } else {
            last_weight_g_ = FILTER_ALPHA * new_w + (1.0f - FILTER_ALPHA) * last_weight_g_;
        }
        return last_weight_g_;
    }

    // Letzter roher 24-bit ADC-Wert (vor Tara-Offset, vor Kalibrierungsfaktor).
    long  get_last_raw_adc()   const { return last_raw_adc_; }

    // Letzter Wert nach Tara-Offset, vor Kalibrierungsfaktor.
    float get_last_raw_value() const { return last_raw_value_; }

    // Tara mit 500 ms Timeout — bricht ab wenn HX711 nicht antwortet.
    // Setzt auch den IIR-Filter zurück, damit der neue Nullpunkt sofort gilt.
    void tare() override {
        if (!scale_.wait_ready_timeout(500)) return;
        scale_.tare();
        nvs_save_tare_offset(scale_.get_offset());
        last_weight_g_    = 0.0f;
        filter_initialized_ = false;
    }

    // Rohwert: wartet bis zu 1 s auf den Sensor, mittelt dann 5 Samples.
    // Gibt 0 zurück wenn der Sensor nicht antwortet (Timeout).
    float get_raw_value() override {
        if (!scale_.wait_ready_timeout(1000)) return 0.0f;
        return scale_.get_value(5);
    }

    void set_calibration_factor(float factor) override {
        calibration_factor_ = factor;
        scale_.set_scale(factor);
        nvs_save_calibration_factor(factor);
    }

private:
    uint8_t        dout_pin_;
    uint8_t        sck_pin_;
    float          calibration_factor_;
    float          last_weight_g_;
    long           last_raw_adc_;
    float          last_raw_value_;
    bool           filter_initialized_;
    mutable HX711  scale_;
};
#endif // !NATIVE_TEST
