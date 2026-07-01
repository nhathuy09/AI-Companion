// ============================================================
//  pixels.h — BD-1 NeoPixel LED ring controller
//  12 LED, PIN 5
//  Goi init_pixels() trong setup()
//  Goi setLedState(LED_XXX) de doi trang thai tu bat ky dau
//  Goi updateLed() trong TaskUI lien tuc
// ============================================================
#pragma once
#include <Adafruit_NeoPixel.h>
#include <math.h>

#define LED_PIN    5
#define LED_COUNT  12

static Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// ── Trang thai LED ────────────────────────────────────────────
enum LedState {
    LED_IDLE,       // Cho — tho nhe mau xanh lam
    LED_LISTENING,  // Dang lang nghe — pulse vang
    LED_STREAMING,  // Dang gui audio — chay xanh la vong tron
    LED_THINKING,   // Gemini dang xu ly — xoay tim
    LED_SPEAKING,   // Dang phat audio — song xanh cyan
    LED_ERROR,      // Loi — nhap do
    LED_WAKEWORD,   // Detect wakeword — flash trang
};

static volatile LedState _ledState = LED_IDLE;
static volatile LedState _ledPrev  = LED_IDLE;
void setLedState(LedState s) {
    if (s != _ledState) {
        _ledPrev  = _ledState;
        _ledState = s;
    }
}

LedState getLedState() { return _ledState; }

// ── Private effect helpers ────────────────────────────────────

// IDLE — tho nhe mau xanh lam (sine breathing)
static void _effect_idle() {
    static uint32_t t0   = 0;
    static uint8_t  step = 0;
    if (millis() - t0 < 20) return;
    t0 = millis();

    uint8_t br = (uint8_t)(32 + 32 * sinf(step * 0.05f));
    strip.setBrightness(br);
    for (int i = 0; i < LED_COUNT; i++)
        strip.setPixelColor(i, strip.Color(0, 80, 255));
    strip.show();
    step++;
}

// LISTENING — pulse vang toan vong
static void _effect_listening() {
    static uint32_t t0   = 0;
    static uint8_t  step = 0;
    if (millis() - t0 < 30) return;
    t0 = millis();

    uint8_t br = (uint8_t)(100 + 100 * sinf(step * 0.12f));
    strip.setBrightness(br);
    for (int i = 0; i < LED_COUNT; i++)
        strip.setPixelColor(i, strip.Color(255, 180, 0));
    strip.show();
    step++;
}

// STREAMING — dot xanh la chay vong tron voi tail mo
static void _effect_streaming() {
    static uint32_t t0  = 0;
    static int      pos = 0;
    if (millis() - t0 < 50) return;
    t0 = millis();

    strip.setBrightness(150);
    strip.clear();
    for (int i = 0; i < 4; i++) {
        int idx = (pos - i + LED_COUNT) % LED_COUNT;
        uint8_t b = (uint8_t)(255 * (4 - i) / 4);
        strip.setPixelColor(idx, strip.Color(0, b, 0));
    }
    strip.show();
    pos = (pos + 1) % LED_COUNT;
}

// THINKING — 2 dot tim doi dien xoay nguoc chieu
static void _effect_thinking() {
    static uint32_t t0  = 0;
    static int      pos = 0;
    if (millis() - t0 < 40) return;
    t0 = millis();

    strip.setBrightness(180);
    strip.clear();
    int pos2 = (pos + LED_COUNT / 2) % LED_COUNT;
    for (int i = 0; i < 3; i++) {
        int idx1 = (pos  - i + LED_COUNT) % LED_COUNT;
        int idx2 = (pos2 - i + LED_COUNT) % LED_COUNT;
        uint8_t b = (uint8_t)(200 * (3 - i) / 3);
        strip.setPixelColor(idx1, strip.Color(b, 0, b));
        strip.setPixelColor(idx2, strip.Color(b/2, 0, b));
    }
    strip.show();
    pos = (pos + 1) % LED_COUNT;
}

// SPEAKING — song lan xanh cyan theo hinh sin
static void _effect_speaking() {
    static uint32_t t0    = 0;
    static float    phase = 0;
    if (millis() - t0 < 25) return;
    t0 = millis();

    strip.setBrightness(200);
    for (int i = 0; i < LED_COUNT; i++) {
        float val = 0.5f + 0.5f * sinf(phase + i * 2.0f * M_PI / LED_COUNT);
        uint8_t b = (uint8_t)(val * 255);
        strip.setPixelColor(i, strip.Color(0, b, b));
    }
    strip.show();
    phase += 0.3f;
    if (phase > 2.0f * M_PI) phase -= 2.0f * M_PI;
}


static void _effect_error() {
    static uint32_t t0    = 0;
    static uint8_t  cnt   = 0;
    static bool     on    = false;
    if (millis() - t0 < 200) return;
    t0 = millis();

    if (cnt >= 6) {
        cnt = 0; on = false;
        setLedState(LED_IDLE);
        strip.clear(); strip.show();
        return;
    }
    on = !on;
    strip.setBrightness(255);
    for (int i = 0; i < LED_COUNT; i++)
        strip.setPixelColor(i, on ? strip.Color(255, 0, 0) : 0);
    strip.show();
    cnt++;
}

static void _effect_wakeword() {
    static uint32_t t0  = 0;
    static uint8_t  cnt = 0;
    if (millis() - t0 < 80) return;
    t0 = millis();

    if (cnt >= 4) {
        cnt = 0;
        setLedState(LED_LISTENING);
        return;
    }
    bool on = (cnt % 2 == 0);
    strip.setBrightness(255);
    for (int i = 0; i < LED_COUNT; i++)
        strip.setPixelColor(i, on ? strip.Color(255, 255, 255) : 0);
    strip.show();
    cnt++;
}
// ── Public: goi trong TaskUI lien tuc ────────────────────────
void updateLed() {
    switch (_ledState) {
        case LED_IDLE:      _effect_idle();      break;
        case LED_LISTENING: _effect_listening(); break;
        case LED_STREAMING: _effect_streaming(); break;
        case LED_THINKING:  _effect_thinking();  break;
        case LED_SPEAKING:  _effect_speaking();  break;
        case LED_ERROR:     _effect_error();     break;
        case LED_WAKEWORD:  _effect_wakeword();  break;
    }
}

void init_pixels() {
    strip.begin();
    strip.clear();
    strip.show();
    strip.setBrightness(50);
    _ledState = LED_IDLE;
    Serial.println("[LED] NeoPixel ring OK (12 LEDs)");
}

void ledOff() {
    strip.clear();
    strip.show();
}