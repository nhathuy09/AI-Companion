// ============================================================
//  BD1_SensorScreen.h  —  Vintage minimal sensor dashboard
//  ST7789 320×240 landscape
//
//  Triết lý render:
//    - drawFull : ~6 lệnh SPI/cell, không arc, không pixel loop
//    - update() : chỉ xoá + vẽ lại vùng số (partial redraw)
//    - Tổng drawFull < 80ms @ SPI 40MHz
//
//  Dùng thẳng biến toàn cục từ Sensor.ino:
//    extern float TempValue, HumiValue, LuxValue;
//    extern int   TvocValue, eco2Value;
// ============================================================
#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

// ─── RGB565 inline helper ────────────────────────────────────
static inline uint16_t V(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint16_t)(r & 0xF8) << 8)
         | ((uint16_t)(g & 0xFC) << 3)
         |  (uint16_t)(b >> 3);
}

// ─── Bảng màu Vintage earth-tone ─────────────────────────────
//  Nền & cấu trúc
#define VT_BG       V( 26, 20, 16)   // #1a1410  nâu đen ấm
#define VT_HDR      V( 18, 15, 10)   // #120f0a  header tối hơn
#define VT_SEP      V( 46, 35, 24)   // #2e2318  separator/grid
#define VT_SBAR     V( 18, 15, 10)   // status bar
#define VT_TEMP     V(200,120, 64)   // amber cũ
#define VT_TEMP_DIM V(107, 74, 40)
#define VT_HUMI     V( 74,136,152)   // teal cũ
#define VT_HUMI_DIM V( 42, 80, 96)
#define VT_LUX      V(184,144, 64)   // vàng khói
#define VT_LUX_DIM  V(107, 88, 32)
#define VT_TVOC     V(120, 88,160)   // tím cũ
#define VT_TVOC_DIM V( 72, 48, 88)
#define VT_ECO2     V( 72,136, 96)   // xanh rêu
#define VT_ECO2_DIM V( 40, 80, 56)
#define VT_IAQ      V(168, 88, 64)   // nâu đỏ
#define VT_IAQ_DIM  V( 96, 48, 40)

//  Text status
#define VT_DIM      V( 74, 56, 40)   // text mờ chung
#define VT_WARN     V(184,144, 64)   // warning = lux color
#define VT_ALERT    V(168, 88, 64)   // alert = iaq color

// ─── Layout 320×240 ──────────────────────────────────────────
#define VT_W        320
#define VT_H        240
#define VT_HDR_H     20
#define VT_SBAR_H    16
#define VT_GRID_Y   (VT_HDR_H + 0)   // grid bắt đầu ngay sau header
#define VT_GRID_H   (VT_H - VT_HDR_H - VT_SBAR_H)

// 3 cột × 2 hàng, gap 1px (màu VT_SEP)
#define VT_COLS      3
#define VT_ROWS      2
#define VT_GAP       1
#define VT_CW       ((VT_W - VT_GAP * (VT_COLS - 1)) / VT_COLS)   // ~106px
#define VT_CH       ((VT_GRID_H - VT_GAP * (VT_ROWS - 1)) / VT_ROWS) // ~101px

// Vùng số trong mỗi cell (chỉ xoá vùng này khi partial update)
// Bắt đầu từ dòng label (y+14) đến hết divider (y + CH - 16)
#define VT_VAL_OFFSET_Y  14
#define VT_VAL_H         (VT_CH - VT_VAL_OFFSET_Y - 10)

// ─── Config mỗi sensor ───────────────────────────────────────
struct VT_Cell {
    const char* label;
    const char* unit;
    uint16_t    accent;
    uint16_t    dim;
    float       minVal;
    float       maxVal;
};

static const VT_Cell VT_CELLS[6] = {
    { "TEMP",  "\xF8""C",  VT_TEMP,  VT_TEMP_DIM,   15.f,  45.f  },
    { "HUMID", "%RH",      VT_HUMI,  VT_HUMI_DIM,    0.f, 100.f  },
    { "LUX",   "lx",       VT_LUX,   VT_LUX_DIM,     0.f,1000.f  },
    { "TVOC",  "ppb",      VT_TVOC,  VT_TVOC_DIM,    0.f, 500.f  },
    { "eCO2",  "ppm",      VT_ECO2,  VT_ECO2_DIM,  400.f,2000.f  },
    { "IAQ",   "idx",      VT_IAQ,   VT_IAQ_DIM,     0.f, 500.f  },
};

// ─── Class ───────────────────────────────────────────────────
class BD1SensorScreen {
public:
    explicit BD1SensorScreen(Adafruit_ST7789& tft) : _tft(tft) {}

    // ── Vẽ toàn màn hình (gọi khi switch sang screen này) ──
    void drawFull(float temp, float humi, float lux, int tvoc, int eco2) {
        _tft.fillScreen(VT_BG);

        // Vẽ grid lines (gap 1px màu separator)
        for (uint8_t c = 1; c < VT_COLS; c++) {
            int16_t gx = VT_CW * c + VT_GAP * (c - 1) + VT_CW;
            // thực ra dùng background fill đơn giản hơn — fill toàn grid rồi fill từng cell
        }

        _drawHeader();

        float vals[6] = { temp, humi, lux,
                          (float)tvoc, (float)eco2,
                          _iaqFrom(tvoc, eco2) };

        for (uint8_t i = 0; i < 6; i++) {
            _drawCellFull(i, vals[i]);
            _prev[i] = vals[i];
        }

        _drawStatusBar(vals[5]);
    }

    // ── Partial update — gọi từ SensorTaskCore sau read_xxx() ──
    void update(float temp, float humi, float lux, int tvoc, int eco2) {
        float vals[6] = { temp, humi, lux,
                          (float)tvoc, (float)eco2,
                          _iaqFrom(tvoc, eco2) };

        // Ngưỡng thay đổi tối thiểu để tránh flicker
        const float thresh[6] = { 0.2f, 1.f, 5.f, 5.f, 10.f, 3.f };
        bool any = false;

        for (uint8_t i = 0; i < 6; i++) {
            if (fabsf(vals[i] - _prev[i]) >= thresh[i]) {
                _drawCellValue(i, vals[i]);   // chỉ update vùng số
                _prev[i] = vals[i];
                any = true;
            }
        }
        if (any) _drawStatusBar(vals[5]);
    }

    // ── Clock header — gọi mỗi giây ──
    void updateClock(const char* hms) {
        _tft.fillRect(VT_W - 56, 5, 54, 10, VT_HDR);
        _tft.setFont(NULL);
        _tft.setTextSize(1);
        _tft.setTextColor(VT_DIM);
        _tft.setCursor(VT_W - 54, 7);
        _tft.print(hms);
    }

private:
    Adafruit_ST7789& _tft;
    float _prev[6] = {};

    // ── Toạ độ góc trên-trái cell ──
    int16_t _cx(uint8_t i) { return (i % VT_COLS) * (VT_CW + VT_GAP); }
    int16_t _cy(uint8_t i) { return VT_GRID_Y + (i / VT_COLS) * (VT_CH + VT_GAP); }

    // ── Header ──
    void _drawHeader() {
        _tft.fillRect(0, 0, VT_W, VT_HDR_H, VT_HDR);

        // Đường accent 1px dưới header — 3 đoạn màu 3 sensor đầu
        _tft.drawFastHLine(0,        VT_HDR_H - 1, VT_W / 3, VT_TEMP);
        _tft.drawFastHLine(VT_W / 3, VT_HDR_H - 1, VT_W / 3, VT_HUMI);
        _tft.drawFastHLine(VT_W*2/3, VT_HDR_H - 1, VT_W / 3, VT_TVOC);

        // Live dot
        _tft.fillCircle(7, VT_HDR_H / 2, 2, VT_ECO2);

        _tft.setFont(NULL);
        _tft.setTextSize(1);
        _tft.setTextColor(VT_LUX);
        _tft.setCursor(14, 7);
        _tft.print("BD-1");
        _tft.setTextColor(VT_DIM);
        _tft.print(" / ENVIRON");
    }

    // ── Vẽ cell đầy đủ (nền + label + số + unit + divider + status) ──
    void _drawCellFull(uint8_t idx, float val) {
        int16_t x = _cx(idx), y = _cy(idx);
        const VT_Cell& c = VT_CELLS[idx];

        // Nền cell
        _tft.fillRect(x, y, VT_CW, VT_CH, VT_BG);

        // Label trên (nhỏ, mờ)
        _tft.setFont(NULL);
        _tft.setTextSize(1);
        _tft.setTextColor(c.dim);
        uint8_t lw = strlen(c.label) * 6;
        _tft.setCursor(x + (VT_CW - lw) / 2, y + 6);
        _tft.print(c.label);

        // Số + unit + divider + status
        _drawCellValue(idx, val);
    }

    // ── Chỉ vẽ phần số + unit + divider + status (partial update) ──
    void _drawCellValue(uint8_t idx, float val) {
        int16_t x = _cx(idx), y = _cy(idx);
        const VT_Cell& c = VT_CELLS[idx];

        // Xoá vùng value (bên dưới label)
        _tft.fillRect(x + 1, y + VT_VAL_OFFSET_Y,
                      VT_CW - 2, VT_VAL_H + 20, VT_BG);

        // ── Giá trị số ──
        char buf[8];
        uint8_t sz;
        if (idx == 0) {                           // TEMP: 1 decimal
            dtostrf(val, 4, 1, buf);
            sz = 2;
        } else if (idx == 4) {                    // eCO2: 4 chữ số, size nhỏ hơn
            snprintf(buf, sizeof(buf), "%d", (int)val);
            sz = (val >= 1000) ? 1 : 2;
        } else {
            snprintf(buf, sizeof(buf), "%d", (int)val);
            sz = ((int)val >= 100) ? 1 : 2;
        }

        _tft.setFont(NULL);
        _tft.setTextSize(sz);
        _tft.setTextColor(c.accent);
        uint16_t tw = strlen(buf) * 6 * sz;
        _tft.setCursor(x + (VT_CW - tw) / 2,
                       y + VT_VAL_OFFSET_Y + 2);
        _tft.print(buf);

        // ── Unit ──
        _tft.setTextSize(1);
        _tft.setTextColor(c.dim);
        uint8_t uw = strlen(c.unit) * 6;
        _tft.setCursor(x + (VT_CW - uw) / 2,
                       y + VT_VAL_OFFSET_Y + sz * 8 + 6);
        _tft.print(c.unit);

        // ── Divider 1px ──
        int16_t divY = y + VT_CH - 20;
        _tft.drawFastHLine(x + VT_CW / 4, divY,
                           VT_CW / 2, V(46, 35, 24));

        // ── Status text ──
        const char* st = _statusOf(idx, val);
        uint8_t sw2 = strlen(st) * 6;
        _tft.setTextColor(c.dim);
        _tft.setCursor(x + (VT_CW - sw2) / 2, divY + 4);
        _tft.print(st);
    }

    // ── Status bar ──
    void _drawStatusBar(float iaq) {
        int16_t y = VT_H - VT_SBAR_H;
        _tft.fillRect(0, y, VT_W, VT_SBAR_H, VT_HDR);
        _tft.drawFastHLine(0, y, VT_W, VT_SEP);

        _tft.setFont(NULL);
        _tft.setTextSize(1);

        uint16_t col;
        const char* msg;
        if      (iaq < 100) { col = VT_DIM;   msg = "SGP30 BH1750 DHT11 — ONLINE"; }
        else if (iaq < 200) { col = VT_WARN;  msg = "WARN — AIR QUALITY DEGRADED";  }
        else                 { col = VT_ALERT; msg = "ALERT — VENTILATE NOW";         }

        _tft.setTextColor(col);
        _tft.setCursor(6, y + 4);
        _tft.print(msg);
    }

    // ── IAQ xấp xỉ từ TVOC + eCO2 ──
    float _iaqFrom(int tvoc, int eco2) {
        float t = constrain(tvoc / 500.f, 0.f, 1.f) * 250.f;
        float c = constrain((eco2 - 400) / 1600.f, 0.f, 1.f) * 250.f;
        return (t + c) * 0.5f;
    }

    // ── Status string mỗi sensor ──
    const char* _statusOf(uint8_t idx, float val) {
        switch (idx) {
            case 0: return val > 35 ? "HIGH" : val < 18 ? "LOW"  : "NORMAL";
            case 1: return val > 80 ? "HIGH" : val < 30 ? "DRY"  : "OPTIMAL";
            case 2: return val > 500? "BRIGHT": val < 50? "DARK" : "INDOOR";
            case 3: return val > 300? "ALERT": val > 150? "ELEV" : "GOOD";
            case 4: return val >1500? "DANGER": val>1000? "HIGH" : val>800? "MOD" : "GOOD";
            case 5: return val < 50 ? "EXCEL": val < 100? "GOOD" : val<200? "MOD" : "POOR";
            default: return "---";
        }
    }
};