#include <Wire.h>
#include "DHT20.h"
#include "global.h"
#include "mainserver.h"
#include "sensor_avg.h"

DHT20 dht20;

// Wait for "Internet ready" signal from main_server_task
void internet_task(void *pvParameters)
{
  while (1)
  {
    // Blocked here until main_server_task calls xSemaphoreGive()
    if (xSemaphoreTake(xBinarySemaphoreInternet, portMAX_DELAY) == pdTRUE)
    {
      Serial.println("[NET] Internet ready");
      // Exercise 5: connect to CoreIOT and publish telemetry here
    }
  }
}

// Read temperature and humidity from DHT20 (I2C1 Grove: SDA=GPIO11, SCL=GPIO12)
void sensor_task(void *pvParameters)
{
  Wire.begin(11, 12);
  dht20.begin();

  while (1)
  {
    int status = dht20.read();
    if (status == DHT20_OK)
    {
      float t = dht20.getTemperature();
      float h = dht20.getHumidity();
      if (!isnan(t) && !isnan(h))
      {
        glob_temperature = t;
        glob_humidity = h;
        addSample(t, h);

        float t_avg = 0, h_avg = 0;
        if (getAverage(&t_avg, &h_avg))
        {
          Serial.printf("[SENSOR] Raw: T=%.2f C, H=%.2f %% | Avg: T=%.2f C, H=%.2f %%\n",
                        t, h, t_avg, h_avg);
        }
      }
      else
      {
        Serial.println("[SENSOR] Failed to read valid values from DHT20");
      }
    }
    else
    {
      Serial.printf("[SENSOR] DHT20 read error: %d\n", status);
    }

    vTaskDelay(pdMS_TO_TICKS(2000)); // 2 seconds
  }
}

void setup()
{
  Serial.begin(115200);

  // 1) Create semaphore BEFORE any task uses it
  xBinarySemaphoreInternet = xSemaphoreCreateBinary();

  xSensorMutex = xSemaphoreCreateMutex();

  // 2) Start tasks
  xTaskCreate(main_server_task, "server", 8192, NULL, 2, NULL);
  xTaskCreate(internet_task, "internet", 4096, NULL, 1, NULL);
  xTaskCreate(sensor_task, "sensor", 4096, NULL, 1, NULL);
}

void loop()
{
  vTaskDelay(pdMS_TO_TICKS(1000));
}
