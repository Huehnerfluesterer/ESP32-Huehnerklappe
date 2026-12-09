#pragma once
#include <Arduino.h>
struct IPAddressStub { String toString() const { return String("192.168.178.42"); } };
#define WL_CONNECTED 3
struct WiFiStub { int RSSI() { return -58; } IPAddressStub localIP() { return {}; } int status() { return WL_CONNECTED; } String macAddress() { return String("A0:B7:65:1C:2E:90"); } String SSID() { return String("Hofnetz"); } };
extern WiFiStub WiFi;
