#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <lorawan.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// =====================
// PIN DEFINITIONS
// =====================
#define ONE_WIRE_BUS 14
#define LED_PIN 25

// =====================
// DS18B20
// =====================
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// =====================
// OLED
// =====================
#define OLED_RESET 4
Adafruit_SSD1306 display(OLED_RESET);

// =====================
// LORA ABP
// =====================
const char *devAddr = "24a8d6a2";
const char *nwkSKey = "627f690d5518221d0000000000000000";
const char *appSKey = "0000000000000000ac109ca07d0410d8";

// =====================
// TIMING
// =====================
unsigned long loraMillis = 0;
const unsigned long loraInterval = 3000;

unsigned long ledMillis = 0;
const unsigned long ledInterval = 250;
bool ledState = false;

// =====================
// THRESHOLD (DOWNLINK)
// =====================
float thresholdTemp = 10.0;   // default awal

// =====================
// LORA BUFFER
// =====================
char myStr[100];
char outStr[255];

// =====================
// RFM PINS
// =====================
const sRFM_pins RFM_pins = {
  .CS = 5,
  .RST = 0,
  .DIO0 = 27,
  .DIO1 = 2,
};

// =====================
// GET TEMPERATURE
// =====================
float getTemperature() {
  sensors.requestTemperatures();
  float t = sensors.getTempCByIndex(0);
  if (t == DEVICE_DISCONNECTED_C) return -127;
  return t;
}

// =====================
// PROCESS DOWNLINK (FINAL)
// =====================
void processDownlink(char *msg) {
  String data = String(msg);
  Serial.print("Parsing downlink: ");
  Serial.println(data);

  int idx = data.indexOf("\"batas\"");

  if (idx >= 0) {
    int colon = data.indexOf(":", idx);
    int end = data.indexOf("}", colon);

    if (colon > 0) {
      float newThreshold = data.substring(colon + 1, end).toFloat();

      if (newThreshold > 0 && newThreshold < 100) {
        thresholdTemp = newThreshold;
        Serial.print("✅ Threshold updated dari web: ");
        Serial.println(thresholdTemp);
      }
    }
  }
}

// =====================
// ALARM TASK (LED)
// =====================
void alarmTask(unsigned long now, float t, String &status) {
  if (t >= thresholdTemp) {
    status = "Warning, suhu naik";

    if (now - ledMillis >= ledInterval) {
      ledMillis = now;
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState);
    }
  } else {
    status = "Aman, suhu beku";
    digitalWrite(LED_PIN, LOW);
    ledState = false;
  }
}

// =====================
// LORA SEND TASK
// =====================
void loraTask(unsigned long now, float t, String status) {
  if (now - loraMillis >= loraInterval) {
    loraMillis = now;

    String payload = "{\"Temp\":" + String(t, 2) +
                     ",\"FoodStatus\":\"" + status + "\"}";
    payload.toCharArray(myStr, sizeof(myStr));

    lora.sendUplink(myStr, strlen(myStr), 0, 1);

    Serial.println(payload);

    display.clearDisplay();
    display.setCursor(0, 0);
    display.print("T: ");
    display.print(t, 2);
    display.println(" C");

    display.setCursor(0, 12);
    display.println(status);

    display.setCursor(0, 24);
    display.print("Limit: ");
    display.print(thresholdTemp, 1);
    display.println(" C");

    display.display();
  }
}

// =====================
// SETUP
// =====================
void setup() {
  Serial.begin(115200);
  sensors.begin();

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  if (!lora.init()) {
    Serial.println("RFM95 not detected");
    while (1);
  }

  lora.setDeviceClass(CLASS_C);
  lora.setDataRate(SF10BW125);
  lora.setChannel(MULTI);
  lora.setTxPower1(15);
  lora.setNwkSKey(nwkSKey);
  lora.setAppSKey(appSKey);
  lora.setDevAddr(devAddr);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println("Freezer Monitor");
  display.display();
  delay(1000);
}

// =====================
// LOOP
// =====================
void loop() {
  unsigned long now = millis();
  float temp = getTemperature();
  String foodStatus;

  // 1️⃣ Alarm LED (cepat)
  alarmTask(now, temp, foodStatus);

  // 2️⃣ Kirim data LoRa (periodik)
  loraTask(now, temp, foodStatus);

  // 3️⃣ Terima downlink threshold (real-time)
  lora.update();
  if (lora.readData(outStr) > 0) {
    Serial.print("Downlink received: ");
    Serial.println(outStr);
    processDownlink(outStr);
  }
}