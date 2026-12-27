#include <Arduino.h>
#include "config.h"
#include "net_client.h"
#include "ble_tracker.h"

void setup() {
    Serial.begin(115200);
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    netInit();
    delay(500);

    Serial.println("\n=== KHOI DONG BLE PRESENCE DETECTOR ===");
    bleInit();
}

void loop() {
    bleScanStep();
    bleCheckTimeout();
    netProcessQueue();
    blePrintStatus();
    delay(500);
}