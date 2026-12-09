#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
extern String climateMac;
extern uint8_t climateSource; // 0 BME (existing local/ESP-NOW setting), 1 Shelly, 2 off
extern unsigned long climateTimeout;
void climateInit();
bool climateSave(uint8_t source, const String &mac, unsigned long timeout);
void climateReceive(const char *topic, const uint8_t *data, unsigned int len);
void climateStatus(JsonDocument &doc);
void climateScanStart();
bool climateScanning();
void climateDiscovery(JsonDocument &doc);
String climateTopic();
