#pragma once
#include <Arduino.h>

// ===== CẤU HÌNH MẠNG & SERVER =====
static const char* WIFI_SSID  = "YOUR_WIFI_SSID";
static const char* WIFI_PASS  = "YOUR_WIFI_PASSWORD";
static const char* SERVER_URL = "http://YOUR_SERVER_IP:5000/api/events";

// ===== PHẦN CỨNG & QUÉT BLE =====
#define LED_PIN         2
#define SCAN_SEC        2
#define SCAN_INT_MS     100
#define SCAN_WIN_MS     60

// ===== BỘ LỌC EMA & HYSTERESIS =====
#define MIN_RSSI        -85
#define EMA_ALPHA       0.25f
#define RSSI_IN         -65.0f
#define RSSI_OUT        -78.0f
#define IN_STREAK       3
#define OUT_TIMEOUT_MS  20000
#define MAX_DEVS        50

// ===== DANH SÁCH THIẾT BỊ ĐÃ BIẾT =====
struct KnownDev {
    const char* name;
    const char* mac;
    const char* uuid;
};

static const KnownDev KNOWN_DEVS[] = {
    {"Khoa", " ", "12345678-1234-1234-1234-1234567890ab"}
};
static const int KNOWN_COUNT = sizeof(KNOWN_DEVS) / sizeof(KNOWN_DEVS[0]);