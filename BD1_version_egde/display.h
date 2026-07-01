// ============================================================
#pragma once
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "Face.h"
#include "SensorScreen.h"
#define TFT_DC    9
#define TFT_CS   10
#define TFT_MOSI 11
#define TFT_SCLK 12
#define TFT_RST  13

// ── Objects ──
Adafruit_ST7789   tft(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);
BD1Face           face(tft);
BD1SensorScreen   sensorScr(tft);

// ── Screen ID ──
enum ScreenID { SCREEN_FACE, SCREEN_SENSOR };
static ScreenID   _currentScreen    = SCREEN_FACE;
static bool       _screenLocked     = false;   
static uint32_t   _lastSwitch       = 0;
static uint32_t   _lastSensorUpdate = 0;

#define SCREEN_AUTO_SWITCH_MS  15000UL   
#define SENSOR_UPDATE_MS        2000UL   

// ── Khởi tạo ──
void init_display() {
    tft.init(240, 320);
    tft.setRotation(1);   // Landscape
    tft.fillScreen(0x0000);
    Serial.println("[Display] ST7789 320x240 ready");
}
// ============================================================
// #pragma once
// #include <SPI.h>
// #include <Adafruit_GFX.h>
// #include <Adafruit_ST7789.h>
// #include "Face.h"
// #include "SensorScreen.h"

// // ── Pin mapping ──
// #define TFT_DC    9
// #define TFT_CS   10
// #define TFT_MOSI 11
// #define TFT_SCLK 12
// #define TFT_RST  13

// SPIClass *spi = new SPIClass(HSPI); 
// Adafruit_ST7789   tft(spi, TFT_CS, TFT_DC, TFT_RST);
// BD1Face           face(tft);
// BD1SensorScreen   sensorScr(tft);
// // ── Screen ID ──
// enum ScreenID { SCREEN_FACE, SCREEN_SENSOR };
// static ScreenID   _currentScreen    = SCREEN_FACE;
// static bool       _screenLocked     = false;
// static uint32_t   _lastSwitch       = 0;
// static uint32_t   _lastSensorUpdate = 0;
// #define SCREEN_AUTO_SWITCH_MS  15000UL
// #define SENSOR_UPDATE_MS        2000UL

// // ── Init ──
// void init_display() {
//     spi->begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
    
//     tft.init(240, 320, SPI_MODE2); // Đôi khi cần SPI_MODE2 tuỳ loại màn hình
//     tft.setSPISpeed(40000000);
//     tft.setRotation(1);   // landscape
//     tft.fillScreen(0x0000);
//     Serial.println("[Display] ST7789 Hardware SPI ready!");
// }

void switchScreen(ScreenID s) {
    if (s == _currentScreen) return;
    _currentScreen = s;
    if (s == SCREEN_FACE) {
        face.begin();
    } else {
        extern float TempValue, HumiValue, LuxValue;
        extern int   TvocValue, eco2Value;
        sensorScr.drawFull(TempValue, HumiValue, LuxValue, TvocValue, eco2Value);
    }
    _lastSwitch = millis(); 
}
void forceSwitchScreen(ScreenID s) {
    _screenLocked = (s == SCREEN_FACE); 
    switchScreen(s);
    _lastSwitch = millis();
}


void onWakeWord() {
    _screenLocked = true;
    switchScreen(SCREEN_FACE);
    face.setState(BD1_THINKING); 
}

void onTTSStart(uint32_t ms) {
    _screenLocked = true;
    switchScreen(SCREEN_FACE);
    face.startTalking();        
}

void onTTSEnd() {
    face.stopTalking();          
    _screenLocked = false;       
    _lastSwitch = millis();      
}


void display_tick() {
    uint32_t now = millis();
    bool isRobotBusy = (face.getState() == BD1_TALKING || face.getState() == BD1_THINKING);
    if (isRobotBusy) {
        _screenLocked = true;
        _lastSwitch = now; 
    }

    if (_currentScreen == SCREEN_FACE) {
        face.update();
        face.checkAutoStop();
        // if (!_screenLocked && face.getState() == BD1_IDLE) {
        //     if (now - _lastSwitch >= SCREEN_AUTO_SWITCH_MS) {
        //         switchScreen(SCREEN_SENSOR);
        //     }
        // }
    } 

    else if (_currentScreen == SCREEN_SENSOR) {
        if (now - _lastSensorUpdate >= SENSOR_UPDATE_MS) {
            _lastSensorUpdate = now;
            extern float TempValue, HumiValue, LuxValue;
            extern int   TvocValue, eco2Value;
            sensorScr.update(TempValue, HumiValue, LuxValue, TvocValue, eco2Value);
            
            char buf[10];
            uint32_t s = now / 1000;
            snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", (s/3600)%24, (s/60)%60, s%60);
            sensorScr.updateClock(buf);
        }
        if (now - _lastSwitch >= SCREEN_AUTO_SWITCH_MS) {
            switchScreen(SCREEN_FACE);
        }
    }
}