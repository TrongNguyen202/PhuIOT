// ================= CẤU HÌNH BLYNK =================
#define BLYNK_TEMPLATE_ID "TMPL6F5p17vdb"
#define BLYNK_TEMPLATE_NAME "Smart Trash Bin"
#define BLYNK_AUTH_TOKEN "5d1OIRXRYmcSkbksPjRaCaNQP4yAnRCb"

#include <Arduino.h>
#include <Adafruit_VL53L0X.h>
#include <HardwareSerial.h>
#include <JQ6500_Serial.h>
#include <ESP32Servo.h>
#include "SRF05.h"
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// Thông tin WiFi
// const char *ssid = "PTIT_WIFI";
// const char *pass = "";
const char *ssid = "Hoang_Phong";
const char *pass = "69126567";
// Virtual pins Blynk
#define VPIN_BUTTON V0   // Nút nhấn đóng/mở
#define VPIN_AQ_GAUGE V1 // Hiển thị chất lượng không khí
#define VPIN_AQ_CHART V2 // Đồ thị chất lượng không khí

// ================= CẤU HÌNH PHẦN CỨNG =================

// MQ135 Air Quality Sensor
#define MQ135_PIN 34 // GPIO34 (ADC1_CH6)

// SRF05 Ultrasonic Sensor
const int trigger = 18; // GPIO18 - Trigger
const int echo = 19;    // GPIO19 - Echo
SRF05 SRF(trigger, echo);

// VL53L0X ToF Sensor (SDA=21, SCL=22)
Adafruit_VL53L0X lox = Adafruit_VL53L0X();

// Servo MG90S
Servo myservo;
#define servoPin 23 // GPIO23

// JQ6500 MP3 Module - UART2
HardwareSerial mp3Serial(2); // dùng UART2 (RX2=16, TX2=17)
JQ6500_Serial mp3(mp3Serial);

// ================= KHAI BÁO HÀM =================
void openLid();  // Khai báo prototype
void closeLid(); // Khai báo prototype

// ================= BIẾN TOÀN CỤC =================
bool openState = false;
unsigned long timeReadSensor = millis();
unsigned long timeWaitOpen = millis();
unsigned long lastBlynkSync = 0; // Thời gian sync Blynk cuối
int dis, dis2;
int airQuality; // Giá trị đọc từ MQ135

// Xử lý nút nhấn từ Blynk
BLYNK_WRITE(VPIN_BUTTON)
{
  int value = param.asInt();
  if (value == 1)
  {
    if (!openState)
    {
      openLid();
      openState = true;
    }
  }
  else
  {
    if (openState)
    {
      closeLid();
      openState = false;
    }
  }
}

// ================= HÀM PHỤ =================
void openLid()
{
  Serial.println("Open lid!");
  myservo.attach(servoPin, 544, 2450);
  delay(200);
  for (int i = 130; i > 0; i -= 5)
  {
    myservo.write(i);
    delay(5);
  }
  myservo.write(0);
  myservo.detach();
}

void closeLid()
{
  Serial.println("Close lid!");
  myservo.attach(servoPin, 544, 2450);
  delay(200);
  for (int i = 0; i < 130; i += 5)
  {
    myservo.write(i);
    delay(5);
  }
  myservo.write(130);
  myservo.detach();
}

// ================= HÀM CHÍNH =================
void setup()
{
  Serial.begin(115200);
  Wire.begin();
  delay(1000);

  Serial.println("=== SMART BIN INITIALIZING ===");

  // Kết nối WiFi và Blynk
  WiFi.begin(ssid, pass);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  Serial.println("Blynk connected");

  // Cảm biến SRF05
  SRF.setCorrectionFactor(1.035);

  // Servo khởi động
  openLid();
  delay(2000);
  closeLid();

  // Cảm biến VL53L0X
  if (!lox.begin())
  {
    Serial.println(F("Failed to boot VL53L0X!"));
  }
  else
  {
    Serial.println(F("VL53L0X Ready"));
  }

  // JQ6500 MP3
  mp3Serial.begin(9600, SERIAL_8N1, 16, 17); // RX=16, TX=17
  delay(1000);                               // Đợi lâu hơn để module khởi động
  mp3.reset();
  delay(500);
  mp3.setVolume(30); // Âm lượng tối đa
  mp3.setLoopMode(MP3_LOOP_NONE);

  // Kiểm tra module
  Serial.println("JQ6500 Status: " + String(mp3.getStatus()));
  Serial.println("JQ6500 Volume: " + String(mp3.getVolume()));
  Serial.println("JQ6500 Files on BUILTIN: " + String(mp3.countFiles(MP3_SRC_BUILTIN)));

  // Phát âm thanh khởi động
  mp3.playFileByIndexNumber(1);
  delay(500); // Đợi để bắt đầu phát
  Serial.println("Playing startup sound...");

  Serial.println("=== SYSTEM READY ===");
}

void loop()
{
  Blynk.run(); // Cần thêm dòng này để Blynk hoạt động

  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);

  if (millis() - timeReadSensor > 500)
  {
    dis = SRF.getCentimeter();
    Serial.println("SRF05 (tay): " + String(dis) + " cm");
    if (measure.RangeStatus != 4)
    {
      dis2 = measure.RangeMilliMeter / 10;
      Serial.println("VL53L0X (rác): " + String(dis2) + " cm");
    }
    else
    {
      Serial.println("VL53L0X out of range");
    }
    timeReadSensor = millis();
  }

  // Đọc cảm biến không khí MQ135
  airQuality = analogRead(MQ135_PIN);
  Serial.println("Air Quality: " + String(airQuality));

  // Gửi dữ liệu lên Blynk
  if (millis() - lastBlynkSync > 1000)
  {                                                // Cập nhật mỗi giây
    Blynk.virtualWrite(VPIN_AQ_GAUGE, airQuality); // Gửi dữ liệu lên Gauge
    Blynk.virtualWrite(VPIN_AQ_CHART, airQuality); // Gửi dữ liệu lên Chart
    lastBlynkSync = millis();
  }

  // Cảnh báo nếu chất lượng không khí kém
  if (airQuality > 2000)
  { // Ngưỡng này có thể điều chỉnh
    if (mp3.getStatus() != MP3_STATUS_PLAYING)
      mp3.playFileByIndexNumber(7); // Thêm file âm thanh 007.mp3 để cảnh báo không khí
  }

  // Nếu phát hiện tay gần thùng
  if (dis < 5)
  {
    if (dis2 > 5)
    {
      // Thùng chưa đầy -> mở nắp
      if (!openState)
      {
        openLid();
        openState = true;
        mp3.reset(); // Reset trước khi phát
        delay(100);
        mp3.playFileByIndexNumber(2); // âm thanh mở nắp
        Serial.println("Playing open sound...");
      }
    }
    else
    {
      // Thùng đầy
      mp3.reset(); // Reset trước khi phát
      delay(100);
      mp3.playFileByIndexNumber(6); // âm thanh báo đầy
      Serial.println("Playing full bin sound...");
    }
    timeWaitOpen = millis();
  }
  else
  {
    // Không có tay -> đóng nắp sau 3 giây
    if (openState && millis() - timeWaitOpen > 3000)
    {
      int num[] = {3, 4, 5};
      int randomIndex = random(0, 3);
      int randomValue = num[randomIndex];

      mp3.reset(); // Reset trước khi phát
      delay(100);
      mp3.playFileByIndexNumber(randomValue); // âm thanh cảm ơn
      Serial.println("Playing thank you sound: " + String(randomValue));

      closeLid();
      openState = false;
    }
  }
}
