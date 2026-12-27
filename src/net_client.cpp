#include "net_client.h"
#include "config.h"
#include <WiFi.h>
#include <HTTPClient.h>

struct Event {
    char mac[18];
    char name[24];
    bool isIn;
    float rssi;
};

static QueueHandle_t eventQ = nullptr;

void netInit() {
    eventQ = xQueueCreate(15, sizeof(Event));

    Serial.printf("\nDang ket noi Wi-Fi: %s ", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) {
        digitalWrite(LED_PIN, !digitalRead(LED_PIN));
        delay(300);
        Serial.print(".");
    }
    digitalWrite(LED_PIN, LOW);

    Serial.println("\n✅ Wi-Fi da ket noi!");
    Serial.print("IP ESP32: ");
    Serial.println(WiFi.localIP());
}

void netPushEvent(const char* mac, const char* name, bool isIn, float rssi) {
    if (!eventQ) return;

    Event ev;
    snprintf(ev.mac, sizeof(ev.mac), "%s", mac);
    snprintf(ev.name, sizeof(ev.name), "%s", name);
    ev.isIn = isIn;
    ev.rssi = rssi;

    xQueueSend(eventQ, &ev, 0);
}

void netProcessQueue() {
    if (!eventQ) return;

    Event ev;
    if (xQueueReceive(eventQ, &ev, 0) != pdTRUE) return;

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("⚠️ Mat ket noi Wi-Fi, bo qua su kien!");
        return;
    }

    HTTPClient http;
    http.begin(SERVER_URL);
    http.addHeader("Content-Type", "application/json");

    char payload[256];
    snprintf(payload, sizeof(payload),
             "{\"mac\":\"%s\",\"label\":\"%s\",\"event\":\"%s\",\"rssi\":%.1f}",
             ev.mac, ev.name, ev.isIn ? "ARRIVAL" : "DEPARTURE", ev.rssi);

    Serial.printf("🌐 HTTP POST: %s\n", payload);
    int code = http.POST(payload);

    if (code > 0) {
        Serial.printf("✅ Thanh cong! HTTP Code: %d\n", code);
    } else {
        Serial.printf("❌ That bai! Loi: %s\n", http.errorToString(code).c_str());
    }
    http.end();
}