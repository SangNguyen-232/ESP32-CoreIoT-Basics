#include "Arduino.h"
#include "DHT20.h"
#include "Wire.h"

DHT20 dht20;

void setup() {
  Serial.begin(115200);
  Wire.begin(GPIO_NUM_11, GPIO_NUM_12);

  while (!dht20.begin()) {
    Serial.println("Initialization failed!");
    delay(1000);
  }
  Serial.println("Initialization successful!");
}

void loop() {
  dht20.read();
  float temperature = dht20.getTemperature();
  float humidity = dht20.getHumidity();
  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.print(" °C, Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");
  Serial.println("----------------------------------------");
  delay(2000);
}