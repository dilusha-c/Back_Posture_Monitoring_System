#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

const int buzzerPin = 5;
const uint8_t espNowChannel = 1;

typedef struct struct_message {
  char command[16];
} struct_message;

struct_message incomingMessage;
bool wifiEverConnected = false;
bool espNowReady = false;
unsigned long lastWifiAttemptMs = 0;
unsigned long buzzerOffAt = 0;
const unsigned long buzzerDurationMs = 1000;
const unsigned long wifiReconnectIntervalMs = 10000;

void startWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.disconnect(true, true);
  Serial.println("Receiver: ESP-NOW-only mode enabled");
  lastWifiAttemptMs = millis();
}

void configureEspNowChannel() {
  esp_err_t channelResult = esp_wifi_set_channel(espNowChannel, WIFI_SECOND_CHAN_NONE);
  if (channelResult != ESP_OK) {
    Serial.print("ESP-NOW channel setup failed: ");
    Serial.println(channelResult);
  }
}

void activateBuzzer() {
  digitalWrite(buzzerPin, HIGH);
  buzzerOffAt = millis() + buzzerDurationMs;
  Serial.println("Buzzer ON");
}

void onDataRecv(const uint8_t* macAddr, const uint8_t* incomingData, int len) {
  (void)macAddr;

  memset(&incomingMessage, 0, sizeof(incomingMessage));
  size_t copyLength = len < (int)sizeof(incomingMessage) ? len : sizeof(incomingMessage);
  memcpy(&incomingMessage, incomingData, copyLength);

  Serial.print("ESP-NOW received: ");
  Serial.println(incomingMessage.command);

  if (strcmp(incomingMessage.command, "BUZZER_ON") == 0) {
    activateBuzzer();
  }
}

void setupEspNow() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  configureEspNowChannel();

  esp_err_t initResult = esp_now_init();
  if (initResult != ESP_OK && initResult != ESP_ERR_ESPNOW_EXIST) {
    Serial.print("ESP-NOW init failed: ");
    Serial.println(initResult);
    espNowReady = false;
    return;
  }

  if (initResult == ESP_ERR_ESPNOW_EXIST) {
    Serial.println("ESP-NOW already initialized");
  }

  esp_now_register_recv_cb(onDataRecv);
  espNowReady = true;
  Serial.print("ESP-NOW receiver ready on channel ");
  Serial.println(WiFi.channel());
}

void setup() {
  Serial.begin(115200);
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  startWiFi();
}

void loop() {
  if (!wifiEverConnected) {
    wifiEverConnected = true;
    Serial.println("Receiver: waiting for ESP-NOW traffic");
  }

  if (!espNowReady) {
    setupEspNow();
  }

  if (buzzerOffAt != 0 && millis() > buzzerOffAt) {
    digitalWrite(buzzerPin, LOW);
    buzzerOffAt = 0;
    Serial.println("Buzzer OFF");
  }

  delay(1);
}
