#define BLYNK_TEMPLATE_ID "TMPL6D37ujzR9"
#define BLYNK_TEMPLATE_NAME "Quickstart Template"
#define BLYNK_AUTH_TOKEN "YxdZdxqzajhRCSP9njIetSveXqPgtgFh"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <Wire.h>
#include <RTClib.h>

// ====== WIFI ======
char ssid[] = "Mao mao";
char pass[] = "20252025";

// ====== CẢM BIẾN ======
#define DHTPIN 14
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

#define SOIL_PIN 34

// ====== RELAY ======
#define RELAY_FAN 12
#define RELAY_PUMP 13

// ====== BLYNK VIRTUAL PINS ======
#define V_TEMP V0
#define V_HUMI V1
#define V_SOIL V2
#define V_FAN  V3
#define V_PUMP V4
#define V_TEMP_THRESHOLD V6
#define V_HUMI_THRESHOLD V7
#define V_PUMP_START V10
#define V_PUMP_STOP V11

// ====== TRẠNG THÁI ======
int manualFan = 0;
int manualPump = 0;

float tempThreshold = 28.0;
float humiThreshold = 70.0;

int pumpStartHour = 6;
int pumpStartMinute = 0;
int pumpStopHour = 18;
int pumpStopMinute = 0;

// ====== DS3231 ======
RTC_DS3231 rtc;

// ====== SETUP ======
void setup() {
  Serial.begin(115200);

  pinMode(RELAY_FAN, OUTPUT);
  pinMode(RELAY_PUMP, OUTPUT);
  digitalWrite(RELAY_FAN, LOW);
  digitalWrite(RELAY_PUMP, LOW);

  dht.begin();

  Wire.begin(26, 27);  // SDA, SCL ESP32
   if (!rtc.begin()) {
    Serial.println("Không tìm thấy DS3231!");
  } else {
    Serial.println("DS3231 OK");
    // Set thời gian 1 lần khi chạy lần đầu
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  Serial.println("Bắt đầu hệ thống...");
}

// ====== BLYNK HANDLERS ======
BLYNK_WRITE(V_FAN) {
  manualFan = param.asInt();
  digitalWrite(RELAY_FAN, manualFan ? HIGH : LOW);
  Blynk.logEvent(manualFan ? "fan_on" : "fan_off");
}

BLYNK_WRITE(V_PUMP) {
  manualPump = param.asInt();
  digitalWrite(RELAY_PUMP, manualPump ? HIGH : LOW);
  Blynk.logEvent(manualPump ? "pump_on" : "pump_off");
}

BLYNK_WRITE(V_TEMP_THRESHOLD) { tempThreshold = param.asFloat(); }
BLYNK_WRITE(V_HUMI_THRESHOLD) { humiThreshold = param.asFloat(); }

BLYNK_WRITE(V_PUMP_START) { 
  String t = param.asString();
  int colon = t.indexOf(':');
  if (colon != -1) {
    pumpStartHour = t.substring(0, colon).toInt();
    pumpStartMinute = t.substring(colon + 1).toInt();
    Serial.print("Giờ bật bơm: "); Serial.print(pumpStartHour); Serial.print(":"); Serial.println(pumpStartMinute);
  }
}

BLYNK_WRITE(V_PUMP_STOP) { 
  String t = param.asString();
  int colon = t.indexOf(':');
  if (colon != -1) {
    pumpStopHour = t.substring(0, colon).toInt();
    pumpStopMinute = t.substring(colon + 1).toInt();
    Serial.print("Giờ tắt bơm: "); Serial.print(pumpStopHour); Serial.print(":"); Serial.println(pumpStopMinute);
  }
}

// ====== LOOP ======
void loop() {
  Blynk.run();

  // ---- Đọc DHT22 ----
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    Serial.println("Lỗi đọc DHT22!");
    return;
  }

  // ---- Hiển thị giờ thực trên Serial ----
  DateTime now = rtc.now();
  Serial.print("Thời gian hiện tại: ");
  if (now.hour() < 10) Serial.print("0");
  Serial.print(now.hour());
  Serial.print(":");
  if (now.minute() < 10) Serial.print("0");
  Serial.print(now.minute());
  Serial.print(":");
  if (now.second() < 10) Serial.print("0");
  Serial.println(now.second());

  // ---- Gửi Blynk ----
  Blynk.virtualWrite(V_TEMP, t);
  Blynk.virtualWrite(V_HUMI, h);

  Serial.print("Temp: "); Serial.print(t);
  Serial.print(" | Humi: "); Serial.print(h);

  // ---- Tự động quạt ----
  if (!manualFan) {
    digitalWrite(RELAY_FAN, t >= tempThreshold ? HIGH : LOW);
  }

  // ---- Tự động bơm ----
  // ---- Tự động bơm theo độ ẩm không khí ----
if (!manualPump) {
    int ch = now.hour();
    int cm = now.minute();

    bool pumpTime = false;
    // Kiểm tra khoảng thời gian bật bơm
    if (pumpStartHour < pumpStopHour ||
        (pumpStartHour == pumpStopHour && pumpStartMinute < pumpStopMinute)) {
      if ((ch > pumpStartHour || (ch == pumpStartHour && cm >= pumpStartMinute)) &&
          (ch < pumpStopHour || (ch == pumpStopHour && cm < pumpStopMinute))) {
        pumpTime = true;
      }
    } else {
      if ((ch > pumpStartHour || (ch == pumpStartHour && cm >= pumpStartMinute)) ||
          (ch < pumpStopHour || (ch == pumpStopHour && cm < pumpStopMinute))) {
        pumpTime = true;
      }
    }

    // Bật bơm nếu đang trong khoảng giờ hoặc độ ẩm không khí < ngưỡng
    if (pumpTime || h < humiThreshold) {
        digitalWrite(RELAY_PUMP, HIGH);
    } else {
        digitalWrite(RELAY_PUMP, LOW);
    }
}


  delay(2000);
}
