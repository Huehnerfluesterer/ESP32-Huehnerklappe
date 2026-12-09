#pragma once
#include <Arduino.h>
#include <WiFiClient.h>
struct PubSubClient { PubSubClient() {} PubSubClient(WiFiClient &) {} bool connected() { return true; } int state() { return 0; } };
