#include "global.h"
#include "mainserver.h"
#include <PubSubClient.h>
 
// TEMPORARY STUBS for task 1 - 3, delete when the real ones exist
float getAvgTemperature() { return glob_temperature; }
float getAvgHumidity()    { return glob_humidity; }
const char* getTempLevel() { return "normal"; }
const char* getHumLevel()  { return "normal"; }
/////////////////////////////////////////////////////////////


// ===== CoreIOT placeholders, fill in later =====
#define COREIOT_HOST   "<HOST>"
#define COREIOT_PORT   1883
#define COREIOT_TOKEN  "<TOKEN>"            // used as MQTT username
#define TOPIC_TELEMETRY "v1/devices/me/telemetry"

#define PUBLISH_PERIOD_MS 10000
#define BACKOFF_MIN_MS    1000
#define BACKOFF_MAX_MS    30000

static WiFiClient   netClient;
static PubSubClient mqtt(netClient);

static bool levelIsDanger(const char *lvl) { return strcmp(lvl, "danger") == 0; }

// Publishes the periodic telemetry. Returns true if it was sent.
static bool publishTelemetry(float t, float h, const char *tl, const char *hl)
{
  char payload[160];
  snprintf(payload, sizeof(payload),
           "{\"temperature\":%.2f,\"humidity\":%.2f,"
           "\"temp_level\":\"%s\",\"hum_level\":\"%s\"}",
           t, h, tl, hl);
  return mqtt.publish(TOPIC_TELEMETRY, payload);
}

// Publishes an alarm message. Returns true if it was sent.
static bool publishAlarm(const char *what, float value)
{
  char payload[128];
  snprintf(payload, sizeof(payload),
           "{\"alarm\":\"%s_danger\",\"alarm_value\":%.2f}", what, value);
  return mqtt.publish(TOPIC_TELEMETRY, payload);
}

// Waits for the "Internet ready" signal
void internet_task(void *pvParameters)
{
  mqtt.setServer(COREIOT_HOST, COREIOT_PORT);
  mqtt.setSocketTimeout(3);        // 3 seconds, connect must not block long
  mqtt.setBufferSize(512);

  while (1) {
    // Blocked here until main_server_task gives the semaphore
    if (xSemaphoreTake(xBinarySemaphoreInternet, portMAX_DELAY) != pdTRUE)
      continue;
    Serial.println("[NET] Internet ready");

    uint32_t backoff = BACKOFF_MIN_MS;
    uint32_t nextTry = millis();
    uint32_t lastPub = 0;
    bool firstPub = true;
    bool tempAlarmActive = false;   // reset on every resume, so a persistent
    bool humAlarmActive  = false;   // danger raises one alarm after reconnecting

    // Stays here while the Internet is available; BOOT sets isWifiConnected = false
    while (isWifiConnected) {

      // A short Wi-Fi drop just pauses publishing; the ESP32 auto-reconnects
      if (WiFi.status() == WL_CONNECTED) {

        if (!mqtt.connected()) {
          // Non-blocking back-off between connection attempts
          if ((int32_t)(millis() - nextTry) >= 0) {
            String clientId = "esp32s3-" + String((uint32_t)ESP.getEfuseMac(), HEX);
            Serial.println("[MQTT] Connecting to broker...");
            if (mqtt.connect(clientId.c_str(), COREIOT_TOKEN, NULL)) {
              Serial.println("[MQTT] Connected");
              backoff = BACKOFF_MIN_MS;
              firstPub = true;                       // publish right after connecting
            } else {
              Serial.printf("[MQTT] Failed, rc=%d, retry in %lu ms\n",
                            mqtt.state(), (unsigned long)backoff);
              nextTry = millis() + backoff;
              backoff = min<uint32_t>(backoff * 2, BACKOFF_MAX_MS);
            }
          }
        }
        else {
          mqtt.loop();

          if (firstPub || (millis() - lastPub >= PUBLISH_PERIOD_MS)) {
            float t = getAvgTemperature();
            float h = getAvgHumidity();
            const char *tl = getTempLevel();
            const char *hl = getHumLevel();

            if (publishTelemetry(t, h, tl, hl)) {
              Serial.println("[MQTT] Telemetry published");
              lastPub = millis();
              firstPub = false;
            }

            // Alarm only on the transition into danger; re-armed when it leaves
            bool tDanger = levelIsDanger(tl);
            bool hDanger = levelIsDanger(hl);

            if (tDanger && !tempAlarmActive) {
              if (publishAlarm("temperature", t)) tempAlarmActive = true;
            } else if (!tDanger) {
              tempAlarmActive = false;
            }

            if (hDanger && !humAlarmActive) {
              if (publishAlarm("humidity", h)) humAlarmActive = true;
            } else if (!hDanger) {
              humAlarmActive = false;
            }
          }
        }
      }
      vTaskDelay(pdMS_TO_TICKS(100));
    }

    // isWifiConnected became false (BOOT -> AP mode): stop cleanly
    if (mqtt.connected()) mqtt.disconnect();
    Serial.println("[NET] Internet lost, MQTT stopped, waiting for semaphore");
  }
}
 
// Dummy sensor task
void sensor_task(void *pvParameters)
{
  while (1) {
    glob_temperature = 28.0 + random(0, 300) / 100.0;   // 28.00..30.99
    glob_humidity    = 60.0 + random(0, 500) / 100.0;   // 60.00..64.99
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}
 
void setup()
{
  Serial.begin(115200);
 
  // 1) Create the semaphore BEFORE any task uses it
  xBinarySemaphoreInternet = xSemaphoreCreateBinary();
 
  // 2) Start the tasks
  xTaskCreate(main_server_task, "server",   8192, NULL, 2, NULL);
  xTaskCreate(internet_task,    "internet", 8192, NULL, 1, NULL);
  xTaskCreate(sensor_task,      "sensor",   2048, NULL, 1, NULL);
}
 
void loop() { vTaskDelay(pdMS_TO_TICKS(1000)); }   // nothing to do

