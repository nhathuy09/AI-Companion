// ============================================================
//  BD1_Face.h  –  Animated robot face for ST7789 (320x240)
//  Mouth states: IDLE, TALKING, HAPPY, THINKING, SLEEPING
// ============================================================
#pragma once
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

// ---------- Color palette (RGB565) ----------
#define BD1_BG          0x0000   // Black screen BG
#define BD1_FACE_BG     0x9FFB   // Mint green  #b2f5e8 → ~0x97F4 approx
#define BD1_FACE_BORDER 0x7E36   // Darker mint border
#define BD1_EYE         0x0000   // Black pupils
#define BD1_EYE_SHINE   0xFFFF   // White shine
#define BD1_MOUTH_DARK  0x0140   // Dark green mouth shell #0d2b22
#define BD1_MOUTH_GREEN 0x0652   // Mid green mouth #00c896
#define BD1_MOUTH_GLOW  0x07F5   // Bright glow #00ffbb
#define BD1_TEETH       0xEFFE   // Near-white teeth
#define BD1_TONGUE      0x0450   // Darker green tongue

// Inline RGB565 converter (if needed at runtime)
static uint16_t BD1_RGB(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// ---------- Layout constants (landscape 320x240) ----------
#define FACE_X      20
#define FACE_Y      10
#define FACE_W      280
#define FACE_H      220
#define FACE_RADIUS 28

// Eyes
#define EYE_L_X     100
#define EYE_R_X     220
#define EYE_Y       100
#define EYE_RX      16
#define EYE_RY      16

// Mouth center
#define MOUTH_CX    160
#define MOUTH_CY    175

// Mouth size limits
#define MOUTH_W         120   // fixed width
#define MOUTH_H_MIN     6     // fully closed
#define MOUTH_H_MAX     48    // fully open
#define MOUTH_INNER_PAD 4     // padding between outer and inner rect

// ---------- Enums ----------
enum BD1MouthState {
    BD1_IDLE,
    BD1_TALKING,
    BD1_HAPPY,
    BD1_THINKING,
    BD1_SLEEPING
};

// ---------- Class ----------
class BD1Face {
public:
    BD1Face(Adafruit_ST7789 &display) : _tft(display) {}

    // Call once after tft.init()
    void begin() {
        _tft.fillScreen(BD1_BG);
        _drawFaceBase();
        _drawEyes(false);
        _mouthH = MOUTH_H_MIN + 4;
        _drawMouth(_mouthH, BD1_MOUTH_GREEN);
    }

    bool update() {
        uint32_t now = millis();

        // Blink check
        if (_state != BD1_SLEEPING && now - _lastBlink > _blinkInterval) {
            _doBlink();
            _lastBlink = now;
            _blinkInterval = 3000 + random(4000);
        }

        // Mouth animation
        if (now - _lastMouthUpdate < _mouthFrameMs) return false;
        _lastMouthUpdate = now;

        switch (_state) {
            case BD1_IDLE:     _animateIdle();     break;
            case BD1_TALKING:  _animateTalking();  break;
            case BD1_HAPPY:    _animateHappy();    break;
            case BD1_THINKING: _animateThinking(); break;
            case BD1_SLEEPING: _animateSleeping(); break;
        }
        return true;
    }

    void setState(BD1MouthState s) {
        if (_state == s) return;
        _state = s;
        _phase = 0;
        _mouthFrameMs = (s == BD1_TALKING) ? 60 : 80;
        // Clear mouth area immediately
        _eraseMouth();
    }

    BD1MouthState getState() { return _state; }

    // Convenience: start talking, auto-stop after ms milliseconds
    void talk(uint32_t durationMs = 2000) {
        setState(BD1_TALKING);
        _talkUntil = millis() + durationMs;
        _autoStop = true;
    }

    // Check auto-stop (call from loop after update())
    void checkAutoStop() {
        if (_autoStop && millis() > _talkUntil) {
            _autoStop = false;
            setState(BD1_IDLE);
        }
    }
    void startTalking()
    {
        _state = BD1_TALKING;
    }

    void stopTalking()
    {
        _state = BD1_IDLE;
    }
private:
    Adafruit_ST7789 &_tft;
    BD1MouthState _state = BD1_IDLE;

    uint8_t  _mouthH       = 8;
    int8_t   _mouthDir     = 1;
    uint8_t  _phase        = 0;

    uint32_t _lastMouthUpdate = 0;
    uint32_t _mouthFrameMs    = 80;
    uint32_t _lastBlink       = 0;
    uint32_t _blinkInterval   = 4000;
    bool     _eyesOpen        = true;

    uint32_t _talkUntil = 0;
    bool     _autoStop  = false;

    // ------------------------------------------------
    // Draw helpers
    // ------------------------------------------------
    void _drawFaceBase() {
        // Rounded face panel (mint green)
        uint16_t faceColor = BD1_RGB(178, 245, 232); // #b2f5e8
        _tft.fillRoundRect(FACE_X, FACE_Y, FACE_W, FACE_H, FACE_RADIUS, faceColor);
        _tft.drawRoundRect(FACE_X, FACE_Y, FACE_W, FACE_H, FACE_RADIUS,
                           BD1_RGB(126, 207, 192));
    }

    void _drawEyes(bool closed) {
        uint16_t faceColor = BD1_RGB(178, 245, 232);
        if (!closed) {
            // Left eye
            _tft.fillEllipse(EYE_L_X, EYE_Y, EYE_RX, EYE_RY, BD1_EYE);
            _tft.fillCircle(EYE_L_X - 5, EYE_Y - 5, 4, 0x3186); // shine
            // Right eye
            _tft.fillEllipse(EYE_R_X, EYE_Y, EYE_RX, EYE_RY, BD1_EYE);
            _tft.fillCircle(EYE_R_X - 5, EYE_Y - 5, 4, 0x3186);
        } else {
            // Blink: draw thin lines
            _tft.fillEllipse(EYE_L_X, EYE_Y, EYE_RX, EYE_RY, faceColor);
            _tft.fillRect(EYE_L_X - EYE_RX, EYE_Y - 2, EYE_RX * 2, 4, BD1_EYE);
            _tft.fillEllipse(EYE_R_X, EYE_Y, EYE_RX, EYE_RY, faceColor);
            _tft.fillRect(EYE_R_X - EYE_RX, EYE_Y - 2, EYE_RX * 2, 4, BD1_EYE);
        }
    }

    // Erase mouth area with face background color
    void _eraseMouth() {
        uint16_t faceColor = BD1_RGB(178, 245, 232);
        int16_t h = MOUTH_H_MAX + 10;
        int16_t y = MOUTH_CY - h / 2;
        _tft.fillRect(MOUTH_CX - MOUTH_W / 2 - 4, y,
                      MOUTH_W + 8, h, faceColor);
    }

    // Draw mouth with given height and glow color
    // mouthH: 0 = fully closed, MOUTH_H_MAX = fully open
    // teethVisible: show teeth strip at top
    // tongueVisible: show tongue bump at bottom
void _drawMouth(uint8_t mouthH, uint16_t glowColor, bool teethVisible = false, bool tongueVisible = false) {
      if (mouthH < MOUTH_H_MIN) mouthH = MOUTH_H_MIN;
      if (mouthH > MOUTH_H_MAX) mouthH = MOUTH_H_MAX;

      uint8_t rx_outer = MOUTH_W / 2;
      uint8_t ry_outer = mouthH / 2;
      uint8_t pad = MOUTH_INNER_PAD;

      // Vẽ từng dòng scanline — chỉ phần NỬA DƯỚI của ellipse (nụ cười)
      // 1. Viền đen (outer)
      int16_t rx1 = rx_outer + pad;
      int16_t ry1 = ry_outer + pad;
      for (int16_t dy = 0; dy <= ry1; dy++) {
          // Tính chiều rộng của ellipse tại dòng dy (từ tâm xuống dưới)
          int16_t half_w = (int16_t)(rx1 * sqrtf(1.0f - (float)(dy * dy) / (float)(ry1 * ry1)));
          int16_t y = MOUTH_CY + dy;
          _tft.drawFastHLine(MOUTH_CX - half_w, y, half_w * 2, BD1_RGB(13, 43, 34));
          // Viền trên (nét thẳng ngang — tạo hình chữ D lật)
          if (dy == 0) {
              _tft.drawFastHLine(MOUTH_CX - half_w, MOUTH_CY, half_w * 2, BD1_RGB(13, 43, 34));
          }
      }
      // Vẽ thêm viền trên dày hơn (2-3px để trông tự nhiên)
      _tft.fillRect(MOUTH_CX - rx1, MOUTH_CY - pad, rx1 * 2, pad * 2, BD1_RGB(13, 43, 34));

      // 2. Lòng miệng màu xanh (inner) — nửa dưới ellipse nhỏ hơn
      for (int16_t dy = 0; dy <= ry_outer; dy++) {
          int16_t half_w = (int16_t)(rx_outer * sqrtf(1.0f - (float)(dy * dy) / (float)(ry_outer * ry_outer)));
          _tft.drawFastHLine(MOUTH_CX - half_w, MOUTH_CY + dy, half_w * 2, glowColor);
      }
      // 3. Răng (nằm sát mép trên, chiều ngang hơi nhỏ hơn miệng)
      if (teethVisible && mouthH > 16) {
          uint8_t teethW = rx_outer * 1.3;
          uint8_t teethH = mouthH * 0.3;
          if (teethH < 5) teethH = 5;
          int16_t teethX = MOUTH_CX - teethW / 2;
          int16_t teethY = MOUTH_CY + 2;
          _tft.fillRoundRect(teethX, teethY, teethW, teethH, teethH / 2, BD1_RGB(235, 255, 235));
      }
      // 4. Lưỡi
      if (tongueVisible && mouthH > 22) {
          uint8_t tongueRx = rx_outer * 0.55;
          uint8_t tongueRy = ry_outer * 0.35;
          int16_t tongueY = MOUTH_CY + ry_outer - tongueRy;
          _tft.fillEllipse(MOUTH_CX, tongueY, tongueRx, tongueRy, BD1_RGB(0, 160, 122));
      }

      _mouthH = mouthH;
}
    // ------------------------------------------------
    // Blink
    // ------------------------------------------------
    void _doBlink() {
        _drawEyes(true);
        delay(80);
        _drawEyes(false);
    }

    void _animateIdle() {
        _phase = (_phase + 3) & 0xFF;
        float s = sinf(_phase * 0.0245f);         
        uint8_t h = (uint8_t)(8 + 4 * (s * 0.5f + 0.5f));
        _eraseMouth();
        _drawMouth(h, BD1_RGB(0, 200, 150));
    }

    // Talking: fast open/close sine, show teeth + tongue
    void _animateTalking() {
        _phase = (_phase + 18) & 0xFF;
        float s = sinf(_phase * 0.0245f);
        float open = s * 0.5f + 0.5f;             // 0..1
        uint8_t h = (uint8_t)(10 + (MOUTH_H_MAX - 10) * open);
        bool showTeeth  = open > 0.35f;
        bool showTongue = open > 0.55f;
        _eraseMouth();
        _drawMouth(h, BD1_RGB(0, 229, 168), showTeeth, showTongue);
    }

    // Happy: wide open, hold, teeth always visible
    void _animateHappy() {
        _phase = (_phase + 6) & 0xFF;
        float s = sinf(_phase * 0.0245f);
        uint8_t h = (uint8_t)(MOUTH_H_MAX - 6 + 6 * (s * 0.5f + 0.5f));
        _eraseMouth();
        _drawMouth(h, BD1_RGB(0, 255, 187), true, false);
    }

    // Thinking: mostly closed, occasional small twitch
    void _animateThinking() {
        _phase = (_phase + 4) & 0xFF;
        uint8_t h = 6;
        if (_phase > 200 && _phase < 220) h = 14;  // brief twitch
        _eraseMouth();
        _drawMouth(h, BD1_RGB(0, 153, 170));
    }

    // Sleeping: very thin, no animation
    void _animateSleeping() {
        if (_phase == 0) {
            _eraseMouth();
            _drawMouth(4, BD1_RGB(0, 85, 68));
            // Eyes closed
            _drawEyes(true);
            _phase = 1;
        }
    }
};