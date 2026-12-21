#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <ESP32Servo.h>
#include <ESP_I2S.h>
#include <Preferences.h>
#include <math.h>
#include "am_thanh_esp32.h"

const char* WIFI_SSID     = "Trong Hung";
const char* WIFI_PASSWORD = "06091980";

const char* MQTT_BROKER   = "q9c68e1c.ala.asia-southeast1.emqxsl.com";
const int   MQTT_PORT     = 8883;
const char* MQTT_USER     = "ThungRacThongMinh";
const char* MQTT_PASSWORD = "12345678";

const char* TOPIC_PUB_STATUS = "thung_rac/status";
const char* TOPIC_PUB_ONLINE = "thung_rac/online";
const char* TOPIC_SUB_CMD    = "thung_rac/cmd";

WiFiClientSecure espClient;
PubSubClient mqtt(espClient);
Servo trashServo;
I2SClass I2S;
Preferences prefs;

const int servoPin     = 13;
const int buttonPin    = 12;
const int trigFrontPin = 14;
const int echoFrontPin = 27;
const int trigLevelPin = 26;
const int echoLevelPin = 35;
const int mq135Pin     = 34;

#define I2S_LRC   32
#define I2S_BCLK  33
#define I2S_DIN   25

const int STOP_US    = 1500;
const int OPEN_US    = 2000;
const int CLOSE_US   = 1000;
const int OPEN_TIME  = 720;
const int CLOSE_TIME = 400;

const int TRIGGER_DIST   = 7;
const float EMPTY_DIST   = 23.0;
const float FULL_DIST    = 4.5;
const unsigned long CLOSE_DELAY_MS = 5000;

const bool ENABLE_MQ135  = true;
const float R1_DIV       = 9680.0;
const float R2_DIV       = 9680.0;
const float RL_VALUE     = 10000.0;
const float VCC_SENSOR   = 5.07;
const float VREF_ESP32   = 3.3;
const float R0_CALIB     = 175550.0;

bool soundEnabled = true;
bool autoMode     = true;
int  volumePct    = 65;
int  odorThreshold = 1050;
int  fireThreshold = 1850;

bool isLidOpen = false;
bool manualHoldOpen = false;
bool autoClosePending = false;

int currentPercent = 0;
int lastGasValue = -1;
float lastGasPpm = -1.0;
String lastGasStatus = "Đang tắt";
int frontDetectCount = 0;

unsigned long lidOpenedAt = 0;
unsigned long lastCloseAt = 0;
unsigned long lastFrontCheckAt = 0;
unsigned long lastHandSeenAt = 0;
unsigned long lastOdorAlertTime = 0;
unsigned long lastFireAlertTime = 0;
unsigned long lastPrintGasTime  = 0;
unsigned long lastMqttReconnect = 0;
unsigned long lastMqttPublish = 0;

void loadSettings() {
  prefs.begin("thung_rac", true);
  soundEnabled  = prefs.getBool("sound", true);
  autoMode      = prefs.getBool("auto", true);
  volumePct     = prefs.getInt("vol", 65);
  odorThreshold = prefs.getInt("odor", 1050);
  fireThreshold = prefs.getInt("fire", 1850);
  prefs.end();
  Serial.printf("[SETTINGS] Sound=%d | Auto=%d | Vol=%d%% | Odor=%d | Fire=%d\n",
                soundEnabled, autoMode, volumePct, odorThreshold, fireThreshold);
}

void saveSettings() {
  prefs.begin("thung_rac", false);
  prefs.putBool("sound", soundEnabled);
  prefs.putBool("auto", autoMode);
  prefs.putInt("vol", volumePct);
  prefs.putInt("odor", odorThreshold);
  prefs.putInt("fire", fireThreshold);
  prefs.end();
  Serial.println("[SETTINGS] Da luu vao Flash!");
}

void setupI2S() {
  I2S.setPins(I2S_BCLK, I2S_LRC, I2S_DIN);
  if (!I2S.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    Serial.println("[LOI] Khong khoi tao duoc I2S MAX98357A!");
  }
}

void playWav(const uint8_t* wavData, unsigned int wavLen, float volScale = -1.0, int tailSilenceMs = 250) {
  if (!soundEnabled || volumePct <= 0) return;

  float volume = (volScale >= 0.0) ? volScale : (volumePct / 100.0);

  unsigned int dataOffset = 44;
  for (unsigned int i = 12; i < wavLen - 8; i++) {
    if (pgm_read_byte(&wavData[i]) == 'd' &&
        pgm_read_byte(&wavData[i + 1]) == 'a' &&
        pgm_read_byte(&wavData[i + 2]) == 't' &&
        pgm_read_byte(&wavData[i + 3]) == 'a') {
      dataOffset = i + 8;
      break;
    }
  }
  if (dataOffset % 2 != 0) dataOffset++;
  if (wavLen <= dataOffset) return;

  unsigned int numSamples = (wavLen - dataOffset) / 2;
  int16_t buffer[256];

  for (unsigned int i = 0; i < numSamples; i += 256) {
    if (!soundEnabled) break;
    unsigned int chunk = min(256u, numSamples - i);
    for (unsigned int j = 0; j < chunk; j++) {
      unsigned int byteIdx = dataOffset + (i + j) * 2;
      uint8_t lowByte  = pgm_read_byte(&wavData[byteIdx]);
      uint8_t highByte = pgm_read_byte(&wavData[byteIdx + 1]);
      int16_t sample   = (int16_t)((highByte << 8) | lowByte);
      buffer[j] = (int16_t)(sample * volume);
    }
    I2S.write((uint8_t*)buffer, chunk * sizeof(int16_t));
  }

  if (tailSilenceMs > 0 && soundEnabled) {
    memset(buffer, 0, sizeof(buffer));
    unsigned int silenceSamples = (16000UL * tailSilenceMs) / 1000;
    for (unsigned int i = 0; i < silenceSamples; i += 256) {
      unsigned int chunk = min(256u, silenceSamples - i);
      I2S.write((uint8_t*)buffer, chunk * sizeof(int16_t));
    }
  }
}

void playDigit(int d) {
  switch (d) {
    case 0: playWav(so_0_wav, so_0_len, -1.0, 20); break;
    case 1: playWav(so_1_wav, so_1_len, -1.0, 20); break;
    case 2: playWav(so_2_wav, so_2_len, -1.0, 20); break;
    case 3: playWav(so_3_wav, so_3_len, -1.0, 20); break;
    case 4: playWav(so_4_wav, so_4_len, -1.0, 20); break;
    case 5: playWav(so_5_wav, so_5_len, -1.0, 20); break;
    case 6: playWav(so_6_wav, so_6_len, -1.0, 20); break;
    case 7: playWav(so_7_wav, so_7_len, -1.0, 20); break;
    case 8: playWav(so_8_wav, so_8_len, -1.0, 20); break;
    case 9: playWav(so_9_wav, so_9_len, -1.0, 20); break;
  }
}

void speakPercent(int pct) {
  if (!soundEnabled || volumePct <= 0 || pct < 0) return;

  if (pct >= 100) {
    playWav(rac_day_wav, rac_day_len, -1.0, 200);
    return;
  }

  playWav(muc_rac_wav, muc_rac_len, -1.0, 30);

  if (pct <= 10) {
    if (pct == 10) {
      playWav(so_10_wav, so_10_len, -1.0, 20);
    } else {
      playDigit(pct);
    }
  } else if (pct < 20) {
    playWav(so_10_wav, so_10_len, -1.0, 20);
    int unit = pct % 10;
    if (unit == 5) {
      playWav(so_lam_wav, so_lam_len, -1.0, 20);
    } else {
      playDigit(unit);
    }
  } else {
    int tens = pct / 10;
    int unit = pct % 10;
    playDigit(tens);
    playWav(so_muoi_wav, so_muoi_len, -1.0, 20);
    if (unit == 1) {
      playWav(so_mot_sac_wav, so_mot_sac_len, -1.0, 20);
    } else if (unit == 5) {
      playWav(so_lam_wav, so_lam_len, -1.0, 20);
    } else if (unit > 0) {
      playDigit(unit);
    }
  }

  playWav(phan_tram_wav, phan_tram_len, -1.0, 200);
}

int readMQ135Average() {
  long sum = 0;
  for (int i = 0; i < 20; i++) {
    sum += analogRead(mq135Pin);
    delay(4);
  }
  return (int)(sum / 20);
}

float calculateMQ135Ppm(int adcVal) {
  if (adcVal <= 10) return 0.0;
  float vOutEsp = (adcVal / 4095.0) * VREF_ESP32;
  float vSensor = vOutEsp * ((R1_DIV + R2_DIV) / R2_DIV);
  if (vSensor <= 0.01) return 0.0;
  if (vSensor >= VCC_SENSOR - 0.01) vSensor = VCC_SENSOR - 0.01;

  float rs = RL_VALUE * ((VCC_SENSOR - vSensor) / vSensor);
  float ratio = rs / R0_CALIB;
  float ppm = 116.6020682 * pow(ratio, -2.769034857);
  if (ppm < 0) ppm = 0;
  if (ppm > 5000) ppm = 5000;
  return ppm;
}

long getFrontDistance() {
  digitalWrite(trigFrontPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigFrontPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigFrontPin, LOW);

  long duration = pulseIn(echoFrontPin, HIGH, 25000);
  if (duration == 0) return 999;
  return duration * 0.034 / 2;
}

int getTrashPercent() {
  float sum = 0;
  int validCount = 0;

  for (int i = 0; i < 7; i++) {
    digitalWrite(trigLevelPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigLevelPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigLevelPin, LOW);

    long duration = pulseIn(echoLevelPin, HIGH, 25000);
    if (duration > 0) {
      float d = duration * 0.034 / 2.0;
      if (d >= 2.0 && d <= 100.0) {
        sum += d;
        validCount++;
      }
    }
    delay(20);
  }

  if (validCount == 0) {
    Serial.println("[MUC RAC] LOI: Khong nhan duoc tin hieu tu HC-SR04 (chan 26/35)!");
    return -1;
  }
  float avgDist = sum / validCount;

  float pct = ((EMPTY_DIST - avgDist) / (EMPTY_DIST - FULL_DIST)) * 100.0;
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;

  currentPercent = (int)pct;

  Serial.print("[MUC RAC] Khoang cach: ");
  Serial.print(avgDist, 1);
  Serial.print(" cm --> ");
  Serial.print(currentPercent);
  Serial.println("%");

  return currentPercent;
}

void publishStatus() {
  if (!mqtt.connected()) return;

  JsonDocument doc;
  doc["lid"] = isLidOpen ? "OPEN" : "CLOSED";
  doc["manual_hold"] = manualHoldOpen;
  doc["auto_mode"] = autoMode;
  doc["percent"] = currentPercent;
  doc["sound"] = soundEnabled;
  doc["volume"] = volumePct;
  doc["gas"] = ENABLE_MQ135 ? lastGasValue : -1;
  doc["gas_ppm"] = ENABLE_MQ135 ? round(lastGasPpm * 10.0) / 10.0 : -1.0;
  doc["gas_status"] = ENABLE_MQ135 ? lastGasStatus : "Đang tắt";
  doc["odor_th"] = odorThreshold;
  doc["fire_th"] = fireThreshold;

  char buffer[300];
  serializeJson(doc, buffer);
  mqtt.publish(TOPIC_PUB_STATUS, buffer);
  Serial.print("[MQTT PUB] ");
  Serial.println(buffer);
}

void openLid(bool isManual = false) {
  if (isLidOpen) return;
  Serial.println(">> Mo nap thung rac...");
  trashServo.writeMicroseconds(OPEN_US);
  delay(OPEN_TIME);
  trashServo.writeMicroseconds(STOP_US);
  isLidOpen = true;
  manualHoldOpen = isManual;
  autoClosePending = !isManual;
  lidOpenedAt = millis();
  lastHandSeenAt = millis();
  publishStatus();
  playWav(mo_nap_wav, mo_nap_len, -1.0, 200);
}

void closeLid(bool checkLevelAfterClose = true) {
  if (!isLidOpen) return;
  Serial.println(">> Dong nap thung rac...");
  trashServo.writeMicroseconds(CLOSE_US);
  delay(CLOSE_TIME);
  trashServo.writeMicroseconds(STOP_US);
  isLidOpen = false;
  manualHoldOpen = false;
  autoClosePending = false;
  lastCloseAt = millis();
  playWav(dong_nap_wav, dong_nap_len, -1.0, 200);

  if (checkLevelAfterClose) {
    delay(500);
    int pct = getTrashPercent();
    publishStatus();
    if (pct >= 0) {
      speakPercent(pct);
    }
  } else {
    publishStatus();
  }
}

void setupWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[WiFi] Dang ket noi ");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    delay(300);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("\n[WiFi] Da ket noi! IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n[WiFi] Chua ket noi duoc, se thu lai sau.");
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  msg.toUpperCase();

  Serial.print("[MQTT SUB] ");
  Serial.print(topic);
  Serial.print(" -> ");
  Serial.println(msg);

  if (msg == "OPEN") {
    openLid(true);
  } else if (msg == "CLOSE") {
    closeLid(true);
  } else if (msg == "CHECK") {
    int pct = getTrashPercent();
    publishStatus();
    if (pct >= 0) speakPercent(pct);
  } else if (msg == "MUTE") {
    soundEnabled = false;
    saveSettings();
    publishStatus();
  } else if (msg == "UNMUTE") {
    soundEnabled = true;
    saveSettings();
    publishStatus();
  } else if (msg == "TOGGLE_SOUND") {
    soundEnabled = !soundEnabled;
    saveSettings();
    publishStatus();
  } else if (msg == "AUTO_ON") {
    autoMode = true;
    saveSettings();
    Serial.println("[CHE DO] Da BAT tu dong mo nap.");
    publishStatus();
  } else if (msg == "AUTO_OFF") {
    autoMode = false;
    saveSettings();
    Serial.println("[CHE DO] Da TAT tu dong mo nap (chi dung nut bam / web).");
    publishStatus();
  } else if (msg.startsWith("VOL:")) {
    int v = msg.substring(4).toInt();
    volumePct = constrain(v, 0, 100);
    saveSettings();
    Serial.printf("[AM LUONG] Dat thanh %d%%\n", volumePct);
    publishStatus();
  } else if (msg.startsWith("ODOR:")) {
    int th = msg.substring(5).toInt();
    odorThreshold = constrain(th, 200, 4000);
    saveSettings();
    Serial.printf("[MQ-135] Nguong mui = %d\n", odorThreshold);
    publishStatus();
  } else if (msg.startsWith("FIRE:")) {
    int th = msg.substring(5).toInt();
    fireThreshold = constrain(th, 500, 4095);
    saveSettings();
    Serial.printf("[MQ-135] Nguong chay = %d\n", fireThreshold);
    publishStatus();
  }
}

void reconnectMQTT() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqtt.connected()) return;
  if (millis() - lastMqttReconnect < 5000) return;

  lastMqttReconnect = millis();
  String clientId = "ESP32_ThungRac_" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.print("[MQTT] Dang ket noi EMQX...");
  if (mqtt.connect(clientId.c_str(), MQTT_USER, MQTT_PASSWORD,
                   TOPIC_PUB_ONLINE, 1, true, "OFFLINE")) {
    Serial.println(" THANH CONG!");
    mqtt.publish(TOPIC_PUB_ONLINE, "ONLINE", true);
    mqtt.subscribe(TOPIC_SUB_CMD);
    publishStatus();
  } else {
    Serial.print(" That bai, rc=");
    Serial.println(mqtt.state());
  }
}

bool isButtonPressed() {
  if (digitalRead(buttonPin) == LOW) {
    delay(35);
    if (digitalRead(buttonPin) == LOW) {
      while (digitalRead(buttonPin) == LOW) delay(15);
      return true;
    }
  }
  return false;
}

void setup() {
  Serial.begin(115200);

  loadSettings();

  pinMode(trigFrontPin, OUTPUT);
  pinMode(echoFrontPin, INPUT);
  pinMode(trigLevelPin, OUTPUT);
  pinMode(echoLevelPin, INPUT);
  pinMode(buttonPin, INPUT_PULLUP);

  if (ENABLE_MQ135) {
    analogReadResolution(12);
    analogSetPinAttenuation(mq135Pin, ADC_11db);
  }

  ESP32PWM::allocateTimer(0);
  trashServo.attach(servoPin, 500, 2500);
  trashServo.writeMicroseconds(STOP_US);

  setupI2S();
  setupWiFi();

  espClient.setInsecure();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);

  getTrashPercent();

  Serial.println("==========================================");
  Serial.println("   THUNG RAC THONG MINH v4 SAN SANG!      ");
  Serial.println("==========================================");
}

void loop() {
  unsigned long now = millis();

  reconnectMQTT();
  if (mqtt.connected()) mqtt.loop();

  if (mqtt.connected() && now - lastMqttPublish >= 3000) {
    lastMqttPublish = now;
    if (!isLidOpen) {
      getTrashPercent();
    }
    publishStatus();
  }

  if (isButtonPressed()) {
    if (!isLidOpen) {
      openLid(true);
    } else if (autoClosePending && !manualHoldOpen) {
      manualHoldOpen = true;
      autoClosePending = false;
      publishStatus();
    } else {
      closeLid(true);
    }
  }

  bool serialTrigger = false;
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'a' || cmd == 'A') serialTrigger = true;
    if (cmd == 'p' || cmd == 'P') {
      int pct = getTrashPercent();
      publishStatus();
      if (pct >= 0) speakPercent(pct);
    }
    if (cmd == 'g' || cmd == 'G') {
      if (ENABLE_MQ135) {
        int adc = readMQ135Average();
        Serial.printf("[TEST MQ-135] ADC = %d | PPM = %.1f\n", adc, calculateMQ135Ppm(adc));
      } else {
        Serial.println("[MQ-135] Dang tat (ENABLE_MQ135 = false).");
      }
    }
    if (cmd == 'm' || cmd == 'M') {
      soundEnabled = !soundEnabled;
      saveSettings();
      publishStatus();
    }
    while (Serial.available() > 0) Serial.read();
  }

  if (manualHoldOpen) return;

  if (autoClosePending && isLidOpen) {
    if (now - lastFrontCheckAt >= 80) {
      lastFrontCheckAt = now;
      long d = getFrontDistance();

      if (d > 2 && d <= TRIGGER_DIST) {
        lastHandSeenAt = now;
      } else {
        if ((now - lidOpenedAt >= 3000) && (now - lastHandSeenAt >= CLOSE_DELAY_MS)) {
          closeLid(true);
        }
      }
    }
    return;
  }

  if (ENABLE_MQ135 && !isLidOpen) {
    lastGasValue = readMQ135Average();
    lastGasPpm   = calculateMQ135Ppm(lastGasValue);

    if (now - lastPrintGasTime >= 2000) {
      Serial.printf("[MQ-135] ADC = %d | PPM = %.1f\n", lastGasValue, lastGasPpm);
      lastPrintGasTime = now;
    }

    if (lastGasValue >= fireThreshold) {
      lastGasStatus = "Cảnh báo cháy";
      if (now - lastFireAlertTime > 15000 || lastFireAlertTime == 0) {
        lastFireAlertTime = now;
        publishStatus();
        playWav(bao_chay_wav, bao_chay_len, min(1.0f, (volumePct / 100.0f) + 0.1f), 300);
      }
    } else if (lastGasValue >= odorThreshold) {
      lastGasStatus = "Có mùi hôi";
      if (now - lastOdorAlertTime > 300000UL || lastOdorAlertTime == 0) {
        lastOdorAlertTime = now;
        publishStatus();
        playWav(mui_hoi_wav, mui_hoi_len, -1.0, 300);
      }
    } else {
      lastGasStatus = "Bình thường";
    }
  }

  if (serialTrigger && !isLidOpen) {
    openLid(false);
    return;
  }

  if (autoMode && !isLidOpen && (now - lastCloseAt >= 1000) && (now - lastFrontCheckAt >= 50)) {
    lastFrontCheckAt = now;
    long frontDist = getFrontDistance();
    if (frontDist > 2 && frontDist <= TRIGGER_DIST) {
      frontDetectCount++;
      if (frontDetectCount >= 2) {
        frontDetectCount = 0;
        openLid(false);
      }
    } else {
      frontDetectCount = 0;
    }
  }
}