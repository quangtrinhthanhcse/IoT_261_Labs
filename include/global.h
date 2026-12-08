#ifndef __GLOBAL_H__
#define __GLOBAL_H__
#include <Arduino.h>
 
// Sensor values (written by the sensor task)
extern float glob_temperature;
extern float glob_humidity;
 
// Credentials of the ESP32's own AP
extern String ssid;
extern String password;
 
// Router credentials from the /settings page
extern String wifi_ssid;
extern String wifi_password;
 
// Network status shared with other tasks
extern bool isWifiConnected;
extern SemaphoreHandle_t xBinarySemaphoreInternet;

// States and timeouts for ex4

enum WifiState { AP_IDLE, CONNECTING, CONNECTED_HANDOFF, STA_ONLY, FAILED };

static WifiState wifiState = AP_IDLE;
static bool connect_requested = false;   // set by handler, consumed by task
static bool ip_delivered = false;        // set by /status when it reports success
static uint32_t handoff_start_ms = 0;
static uint32_t ip_delivered_ms = 0;
static uint32_t bootLowSince = 0;        // non-blocking debounce

const uint32_t CONNECT_TIMEOUT_MS = 10000;
const uint32_t HANDOFF_GRACE_MS   = 2000;   // after the phone read the IP
const uint32_t HANDOFF_MAX_MS     = 30000;  // if the phone never polls

#endif
