#pragma once
#include <Arduino.h>

void netInit();
void netPushEvent(const char* mac, const char* name, bool isIn, float rssi);
void netProcessQueue();