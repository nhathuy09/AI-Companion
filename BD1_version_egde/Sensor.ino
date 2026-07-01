#include <wire.h>
#include <Adafruit_SGP30.h>
#include <Adafruit_NeoPixel.h>
#include <LD2450.h>
#include <DHT.h>
#include <BH1750.h>

// =================khai báo chân kết nối==================
// SPG30 sensor
#define I2C_SDA 1
#define I2C_SCL 2
Adafruit_SGP30 sgp;
//BH1750 sensor
BH1750 lightMeter;
// DHT11 sensor (temperature sensor)
#define DHTPIN 21
#define DHTTYPE DHT11
DHT dht(DHTPIN,DHTTYPE);
// Khai báo các biến toàn cục
float TempValue = 0.0;
float HumiValue = 0.0;
float LuxValue = 0.0;
int TvocValue = 0;
int eco2Value = 0;
// ======================Các hàm đọc giá trị cảm biến============
void declaration_sensor(){
  Serial.println("[Sensor] Khởi tạo các cảm biến...");
  // Khởi động DHT11
  dht.begin();
  Serial.println("[Sensor] Cảm biến DHT11 đã sẵn sàng.");

  Wire.begin(I2C_SDA, I2C_SCL);

  if(!sgp.begin(&Wire)){
    Serial.println("Lỗi: Kiểm tra lại kết nối chân SDA (21) và SCL (33) của SGP30");
  }
  Serial.print("[Sensor] Kết nối SGP30 thành công! Serial: #");
  Serial.print(sgp.serialnumber[0], HEX);
  Serial.print(sgp.serialnumber[1], HEX);
  Serial.println(sgp.serialnumber[2], HEX);
  Serial.println("[Sensor] SGP30 đang khởi động (Đợi 15s để ổn định giá trị...)");
  if(lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)){
    Serial.println("BH1750 sẵn sàng");
  }
  else{
    Serial.println("Không tìm thấy BH1750");
  }
  Serial.println("--- SETUP FINISHED ---");
}
// SPG30 Sensor
void read_SGP30(){
  if(!sgp.IAQmeasure()){
    Serial.print("Error: Không thể đọc giá trị cảm biến SGP30"); 
    return;  
  }
  TvocValue=sgp.TVOC;
  eco2Value=sgp.eCO2;
  if (!sgp.IAQmeasureRaw()) {
    Serial.println("Lỗi đọc Raw Data");
    return ;
  }
  // Serial.print("TVOC: "); 
  // Serial.print(TvocValue); 
  // Serial.print(" ppb\t | \t"); 
  // Serial.print("eCO2: "); 
  // Serial.print(eco2Value); 
  // Serial.println(" ppm");
}
// BH1750
void read_BH1750(){
  LuxValue= lightMeter.readLightLevel();
  // Serial.print("Độ sáng: ");
  // Serial.print(LuxValue);
  // Serial.println(" lux");
}
// DHT11
void read_DHT11(){
  // Đọc độ ẩm (Phần trăm %)
  HumiValue = dht.readHumidity();
  // Đọc nhiệt độ (độ C)
  TempValue = dht.readTemperature();
  if (isnan(HumiValue) || isnan(TempValue)) {
    Serial.println(" Lỗi: Không đọc được dữ liệu từ DHT11!.");
    return;
  }
  // } else {
  //   Serial.print("Humidity: ");
  //   Serial.print(HumiValue);
  //   Serial.print("%");

  //   Serial.print("  |  ");

  //   Serial.print("Temperature: ");
  //   Serial.print(TempValue);
  //   Serial.print("°C \n");
  // }

}

