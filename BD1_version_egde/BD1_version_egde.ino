
#include <Arduino.h>
#include <WiFi.h>

#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <WebSocketsClient.h>
#include <driver/i2s.h>
#include "display.h"   
const char* ssid = "Van Ut_Lau 4-5";
const char* pass = "vanut1978@";
const char* MQTT_SERVER  = "192.168.1.3";
// const char* MQTT_SERVER  = "54.227.17.138";
const int   MQTT_PORT    = 1883;
const char* MQTT_ID      = "bd1_hub";
const char* TOPIC_SENSOR = "BD1/sensor";
const char* TOPIC_SUB    = "BD1/listening";
const char* WS_SERVER    = "192.168.1.3";
// const char* WS_SERVER    = "54.227.17.138";
const int   WS_PORT      = 1880;
const char* WS_PATH      = "/ws/bd1-audio";
WiFiClient       espClient;
PubSubClient     mqttClient(espClient);
WebSocketsClient websocket;
TaskHandle_t DisplayTaskHandle;
#define MIC_WS    38
#define MIC_SCK   7
#define MIC_SD    15
#define MIC_PORT  I2S_NUM_0
// AMPli
#define SPK_DIN   18
#define SPK_BCLK  3
#define SPK_LRC   16
#define SPK_PORT  I2S_NUM_1
#define SAMPLE_RATE_MIC   16000
#define SAMPLE_RATE_SPK   24000
#define MIC_BUFFER_LEN    512
#define SPK_CHUNK         512  
#define AUDIO_QUEUE_DEPTH 24

static int32_t micRaw[MIC_BUFFER_LEN];
static int16_t micPCM[MIC_BUFFER_LEN];
static int16_t spkStereo[SPK_CHUNK * 2];

static bool isSpeaking = false;
static volatile uint32_t audioByteCount = 0;
static uint32_t lastDebugMs = 0;
static int32_t hpf_z    = 0;
static int16_t peak_max = 0;

extern BD1Face face;
extern float TempValue, HumiValue, LuxValue;
extern int   TvocValue, eco2Value;

void connectWiFi(); 
void connectMQTT(); 
void init_display(); 
void init_BD1_Audio_System();
void declaration_sensor(); 
void read_DHT11(); 
void read_SGP30(); 
void read_BH1750();
void webSocketEvent(WStype_t, uint8_t*, size_t);
void init_BD1_Audio_System() ;
void IRAM_ATTR playAudioChunk(const uint8_t *data, size_t length);
void displayTaskCode(void * parameter) {
    Serial.printf("[TASK] Màn hình chạy trên Core %d\n", xPortGetCoreID());
    for(;;) {
        display_tick();
        vTaskDelay(pdMS_TO_TICKS(15)); 
    }
}
void webSocketEvent(WStype_t type, uint8_t *payload, size_t length) {
    switch (type) {
    case WStype_DISCONNECTED:
        Serial.println("[WS] Disconnected");
        isSpeaking = false;
        face.setState(BD1_SLEEPING);
        break;
    case WStype_CONNECTED:
        Serial.printf("[WS] Connected: %s\n", payload);
        switchScreen(SCREEN_FACE);
        face.setState(BD1_IDLE);
        websocket.sendTXT("{\"type\":\"hello\",\"msg\":\"BD-1 ready\"}");
        break;
    case WStype_TEXT: {
        JsonDocument doc;
        if (deserializeJson(doc, payload, length) != DeserializationError::Ok) {
            Serial.printf("[WS] Text: %s\n", (char*)payload);
            break;
        }
        const char *msgType = doc["type"] | "";
        if (strcmp(msgType, "status") == 0) {
            const char *msg = doc["msg"] | "";
            if (strcmp(msg, "speaking_start") == 0) {
                isSpeaking     = true;
                audioByteCount = 0;
                lastDebugMs    = millis();
                i2s_zero_dma_buffer(SPK_PORT);
                Serial.println("[BD-1] Speaking...");
                onTTSStart(0);
            }
            else if (strcmp(msg, "speaking_end") == 0) {
                isSpeaking = false;
                i2s_zero_dma_buffer(SPK_PORT);
                onTTSEnd();
                Serial.printf("[BD-1] Done. %lu bytes\n", audioByteCount);
            }
            else if (strcmp(msg, "ready") == 0) {
                Serial.println("[BD-1] Ready — waiting wakeword...");
                face.setState(BD1_IDLE);
            }
            else if (strcmp(msg, "error") == 0) {
                Serial.printf("[BD-1] Error: %s\n", doc["detail"] | "unknown");
                isSpeaking = false;
                face.setState(BD1_IDLE);
            }
        }
        else if (strcmp(msgType, "display") == 0) {
            const char *screen = doc["screen"] | "face";
            if (strcmp(screen, "sensor") == 0) {
                switchScreen(SCREEN_SENSOR);
                Serial.println("[Display] → Sensor");
            } else {
                switchScreen(SCREEN_FACE);
                Serial.println("[Display] → Face");
            }
        }
        else if (strcmp(msgType, "wakeword") == 0) {
            Serial.println("[BD-1] Wakeword!");
            onWakeWord();
        }
        break;
    }
    case WStype_BIN:
        if (isSpeaking && length > 0) {
            playAudioChunk(payload, length);
        }
        break;
    case WStype_ERROR:
        Serial.println("[WS] Error");
        break;
    default:
        break;
    }
}
void sendMicToServer() {
    if (!websocket.isConnected()) return;

    size_t bytesRead = 0;
    i2s_read(MIC_PORT, micRaw, sizeof(micRaw), &bytesRead, portMAX_DELAY);
    int samples = bytesRead / sizeof(int32_t);
    if (samples <= 0) return;

    int16_t peak = 0;
    for (int i = 0; i < samples; i++) {
        int32_t raw = micRaw[i] >> 11;
        hpf_z += (raw - hpf_z) >> 7;
        int32_t filtered = raw - hpf_z;

        if (filtered >  32767) filtered =  32767;
        if (filtered < -32768) filtered = -32768;
        micPCM[i] = (int16_t)filtered;

        int16_t a = abs(micPCM[i]);
        if (a > peak) peak = a;
    }

    if (peak > peak_max) peak_max = peak;

    static uint32_t lastMicLog = 0;
    if (millis() - lastMicLog > 2000) {
        lastMicLog = millis();
        Serial.printf("[MIC] Peak=%d MaxPeak=%d\n", peak, peak_max);
        peak_max = 0;
    }

    websocket.sendBIN((uint8_t*)micPCM, samples * sizeof(int16_t));
}
void IRAM_ATTR playAudioChunk(const uint8_t *data, size_t length) {
    const int16_t *mono = (const int16_t*)data;
    int totalSamples    = length / sizeof(int16_t);
    int offset          = 0;

    while (offset < totalSamples) {
        int take = totalSamples - offset;
        if (take > SPK_CHUNK) take = SPK_CHUNK;

        for (int j = 0; j < take; j++) {
            int16_t s        = mono[offset + j];
            spkStereo[j * 2]     = s;
            spkStereo[j * 2 + 1] = s;
        }

        size_t written = 0;
        i2s_write(SPK_PORT,
                  spkStereo,
                  take * 2 * sizeof(int16_t),
                  &written,
                  portMAX_DELAY);
        offset += take;
    }
    audioByteCount += length;
}
void connectWiFi() {
    Serial.print("[WiFi] Ket noi: ");
    Serial.println(ssid);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid, pass);

    int timeout = 0;
    while (WiFi.status() != WL_CONNECTED && timeout < 30) {
        delay(500);
        Serial.print(".");
        timeout++;
    }
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("\n[WiFi] That bai! Restart...");
        delay(1000);
        ESP.restart();
    }
    Serial.printf("\n[WiFi] OK — IP: %s\n", WiFi.localIP().toString().c_str());
}
void connectMQTT() {
    static uint32_t t = 0;
    if (millis()-t < 5000) return; t = millis();
    if (mqttClient.connect(MQTT_ID)) {
        mqttClient.subscribe(TOPIC_SUB);
        Serial.println("[MQTT] OK");
    }
}
void setup() {
    Serial.begin(115200);
    Serial.println("=== BD-1 BOOT ===");

    init_display();  
    init_BD1_Audio_System();
    declaration_sensor();
    connectWiFi();
    mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
    mqttClient.setBufferSize(512);
    websocket.begin(WS_SERVER, WS_PORT, WS_PATH);
    websocket.onEvent(webSocketEvent);
    websocket.setReconnectInterval(3000);
    websocket.enableHeartbeat(15000,3000,2);
    face.begin();
    face.setState(BD1_IDLE);
    switchScreen(SCREEN_FACE);
    xTaskCreatePinnedToCore(
        displayTaskCode,   // Hàm thực thi Task
        "DisplayTask",     // Tên Task
        10000,             // Dung lượng Stack (10KB - đủ lớn cho các lệnh vẽ)
        NULL,              // Tham số truyền vào
        1,                 // Độ ưu tiên (1 là thấp, ưu tiên mạng/audio ở Core 1)
        &DisplayTaskHandle,// Handle lưu trữ
        0                  // Gắn vào Core 0 (Core 1 là loop mặc định)
    );
    Serial.println("[BD-1] Ready");
}
void loop() {
  // display_tick();
   websocket.loop();
   if (!mqttClient.connected()) connectMQTT();
   mqttClient.loop();
    if (!isSpeaking) {
        sendMicToServer();
    }
    if (isSpeaking && millis() - lastDebugMs > 2000) {
        lastDebugMs = millis();
        Serial.printf("[AUDIO] Playing... %lu bytes\n", audioByteCount);
    }
    static uint32_t lastSensor = 0;
       if (millis() - lastSensor >= 2000) {
            lastSensor = millis();
            read_DHT11();
            read_SGP30();
            read_BH1750();
            if (mqttClient.connected()) {
                JsonDocument doc;
                doc["temperature"] = TempValue;
                doc["humidity"]    = HumiValue;
                doc["tvoc"]        = TvocValue;
                doc["eco2"]        = eco2Value;
                doc["light"]       = LuxValue;
                char buf[256];
                serializeJson(doc, buf);
                mqttClient.publish(TOPIC_SENSOR, buf);
            }
        }
}

