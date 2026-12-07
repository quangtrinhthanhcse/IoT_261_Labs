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

// PLACEHOLDER VALUES, DELETE LATER, since task 5 need task 1 - 3
// Exercise 1: averaged values
float getAvgTemperature();
float getAvgHumidity();
// Exercises 2 and 3: levels, returning "normal", "warning" or "danger"
const char* getTempLevel();
const char* getHumLevel();

#endif

