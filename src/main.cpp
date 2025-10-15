#include "Arduino.h"
#include "DHT20.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "Wire.h"

SemaphoreHandle_t i2c_mutex = NULL;

void TaskDHT20(void *pvParameters) {
  DHT20 dht20;

  bool init_success = false;
  while (!init_success) {
    if (xSemaphoreTake(i2c_mutex, portMAX_DELAY) == pdTRUE) {
      if (dht20.begin()) {
        init_success = true;
        Serial.println("Initialization successful!");
      } else {
        Serial.println("Initialization failed!");
      }
      xSemaphoreGive(i2c_mutex);
    }
    if (!init_success) {
      vTaskDelay(1000 / portTICK_PERIOD_MS);  
    }
  }

  while (1) {
    if (xSemaphoreTake(i2c_mutex, portMAX_DELAY) == pdTRUE) {
      dht20.read();
      float temperature = dht20.getTemperature();
      float humidity = dht20.getHumidity();
      Serial.print("Temperature: ");
      Serial.print(temperature);
      Serial.print(" °C, Humidity: ");
      Serial.print(humidity);
      Serial.println(" %");
      Serial.println("----------------------------------------");
      xSemaphoreGive(i2c_mutex);
    }
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(GPIO_NUM_11, GPIO_NUM_12);  

  i2c_mutex = xSemaphoreCreateMutex();
  if (i2c_mutex == NULL) {
    Serial.println("Mutex creation failed!");
    while (1);
  }

  xTaskCreatePinnedToCore(
      TaskDHT20,       
      "TaskDHT20",     
      2048,            
      NULL,            
      2,               
      NULL,            
      tskNO_AFFINITY  
  );
}

void loop() {

}
