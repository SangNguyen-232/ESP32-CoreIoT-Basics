#include <WiFi.h>
#include <Arduino_MQTT_Client.h>
#include <ThingsBoard.h>
#include "DHT20.h"
#include "Wire.h"

#define LED_PIN 48
#define SDA_PIN GPIO_NUM_11
#define SCL_PIN GPIO_NUM_12

constexpr char WIFI_SSID[] = "ACLAB";
constexpr char WIFI_PASSWORD[] = "ACLAB2023";
constexpr char TOKEN[] = "7s5pokn2se622pzn1jxu";
constexpr char THINGSBOARD_SERVER[] = "app.coreiot.io";
constexpr uint16_t THINGSBOARD_PORT = 1883U;

constexpr uint32_t MAX_MESSAGE_SIZE = 1024U;
constexpr uint32_t SERIAL_DEBUG_BAUD = 115200U;

constexpr int telemetrySendInterval = 5000;   
constexpr int ledBlinkInterval = 1000;         

WiFiClient wifiClient;
Arduino_MQTT_Client mqttClient(wifiClient);
ThingsBoard tb(mqttClient, MAX_MESSAGE_SIZE);
DHT20 dht20;

volatile bool ledState = false;
volatile bool attributesChanged = false;

TaskHandle_t Task_WiFiAndMQTT_Handle;
TaskHandle_t Task_DHT20_Handle;
TaskHandle_t Task_LED_Handle;

RPC_Response setLedSwitchState(const RPC_Data &data) {
  bool newState = data;
  ledState = newState;
  digitalWrite(LED_PIN, newState);
  attributesChanged = true;
  return RPC_Response("setLedSwitchValue", newState);
}

const std::array<RPC_Callback, 1U> callbacks = {
  RPC_Callback{"setLedSwitchValue", setLedSwitchState}
};

void InitWiFi() {
  Serial.println("Connecting to WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    vTaskDelay(500 / portTICK_PERIOD_MS);
  }
  Serial.println("\nConnected to WiFi!");
}

void Task_WiFiAndMQTT(void *pvParameters) {
  (void) pvParameters;
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      InitWiFi();
    }

    if (!tb.connected()) {
      Serial.println("Connecting to ThingsBoard...");
      if (tb.connect(THINGSBOARD_SERVER, TOKEN, THINGSBOARD_PORT)) {
        tb.sendAttributeData("macAddress", WiFi.macAddress().c_str());
        tb.RPC_Subscribe(callbacks.cbegin(), callbacks.cend());
        Serial.println("Connected to ThingsBoard!");
      } else {
        Serial.println("MQTT connect failed, retrying...");
      }
    }

    if (attributesChanged) {
      attributesChanged = false;
      tb.sendAttributeData("ledState", ledState);
    }

    tb.loop();  
    vTaskDelay(100 / portTICK_PERIOD_MS);  
  }
}

void Task_DHT20(void *pvParameters) {
  (void) pvParameters;
  unsigned long lastSend = 0;
  for (;;) {
    unsigned long now = millis();
if (now - lastSend > telemetrySendInterval) {
      lastSend = now;

      dht20.read();
      float temperature = dht20.getTemperature();
      float humidity = dht20.getHumidity();

      if (isnan(temperature) || isnan(humidity)) {
        Serial.println("Failed to read from DHT20!");
      } else {
        Serial.printf("Temperature: %.2f °C, Humidity: %.2f %%\n", temperature, humidity);
        tb.sendTelemetryData("temperature", temperature);
        tb.sendTelemetryData("humidity", humidity);
      }
    }
    vTaskDelay(100 / portTICK_PERIOD_MS);
  }
}

void Task_LED(void *pvParameters) {
  (void) pvParameters;
  unsigned long lastBlink = 0;
  bool blinkState = false;
  for (;;) {
    if (millis() - lastBlink > ledBlinkInterval) {
      lastBlink = millis();
      blinkState = !blinkState;
      digitalWrite(LED_PIN, blinkState);
    }
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }
}

void setup() {
  Serial.begin(SERIAL_DEBUG_BAUD);
  pinMode(LED_PIN, OUTPUT);
  Wire.begin(SDA_PIN, SCL_PIN);
  dht20.begin();
  InitWiFi();

  xTaskCreatePinnedToCore(Task_WiFiAndMQTT, "WiFi_MQTT", 8192, NULL, 2, &Task_WiFiAndMQTT_Handle, 0);
  xTaskCreatePinnedToCore(Task_DHT20, "DHT20", 4096, NULL, 1, &Task_DHT20_Handle, 1);
  xTaskCreatePinnedToCore(Task_LED, "LED", 2048, NULL, 1, &Task_LED_Handle, 1);
}

void loop() {

}
