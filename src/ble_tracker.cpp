#include "ble_tracker.h"
#include "config.h"
#include "net_client.h"
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <limits.h>

struct Device {
    bool active;
    char mac[18];
    char name[24];
    float emaRssi;
    int rawRssi;
    bool inRoom;
    int streak;
    unsigned long lastSeen;
};

static Device devs[MAX_DEVS];
static portMUX_TYPE devMux = portMUX_INITIALIZER_UNLOCKED;
static NimBLEScan* scanner = nullptr;

static void getDevName(NimBLEAdvertisedDevice* adv, const char* mac, char* out, size_t len) {
    for (int i = 0; i < KNOWN_COUNT; i++) {
        if (strcmp(mac, KNOWN_DEVS[i].mac) == 0 ||
            adv->isAdvertisingService(NimBLEUUID(KNOWN_DEVS[i].uuid))) {
            snprintf(out, len, "%s", KNOWN_DEVS[i].name);
            return;
        }
    }
    if (adv->haveName() && adv->getName().length() > 0) {
        snprintf(out, len, "Guest(%s)", adv->getName().c_str());
    } else {
        snprintf(out, len, "Guest");
    }
}

static int findSlot(const char* mac) {
    int emptyIdx = -1;
    int oldAwayIdx = -1;
    unsigned long oldest = ULONG_MAX;

    for (int i = 0; i < MAX_DEVS; i++) {
        if (devs[i].active && strcmp(devs[i].mac, mac) == 0) return i;
        if (!devs[i].active && emptyIdx == -1) emptyIdx = i;
        if (devs[i].active && !devs[i].inRoom && devs[i].lastSeen < oldest) {
            oldest = devs[i].lastSeen;
            oldAwayIdx = i;
        }
    }
    return (emptyIdx != -1) ? emptyIdx : oldAwayIdx;
}

class ScanCB : public NimBLEAdvertisedDeviceCallbacks {
    void onResult(NimBLEAdvertisedDevice* adv) override {
        int raw = adv->getRSSI();
        if (raw < MIN_RSSI) return;

        std::string macCpp = adv->getAddress().toString();
        const char* mac = macCpp.c_str();
        unsigned long now = millis();

        bool evIn = false;
        bool evOut = false;
        char nameBuf[24] = {0};
        float emaBuf = 0.0f;

        portENTER_CRITICAL(&devMux);
        int idx = findSlot(mac);
        if (idx != -1) {
            Device& d = devs[idx];
            if (!d.active || strcmp(d.mac, mac) != 0) {
                d.active = true;
                snprintf(d.mac, sizeof(d.mac), "%s", mac);
                getDevName(adv, mac, d.name, sizeof(d.name));
                d.emaRssi = (float)raw;
                d.inRoom = false;
                d.streak = 0;
            } else {
                d.emaRssi = EMA_ALPHA * (float)raw + (1.0f - EMA_ALPHA) * d.emaRssi;
            }

            d.rawRssi = raw;
            d.lastSeen = now;

            if (!d.inRoom) {
                if (d.emaRssi >= RSSI_IN) {
                    if (++d.streak >= IN_STREAK) {
                        d.inRoom = true;
                        d.streak = 0;
                        evIn = true;
                    }
                } else {
                    d.streak = 0;
                }
            } else if (d.emaRssi < RSSI_OUT) {
                d.inRoom = false;
                evOut = true;
            }

            snprintf(nameBuf, sizeof(nameBuf), "%s", d.name);
            emaBuf = d.emaRssi;
        }
        portEXIT_CRITICAL(&devMux);

        if (evIn || evOut) {
            netPushEvent(mac, nameBuf, evIn, emaBuf);
            Serial.printf("\n%s %-16s (%s) | EMA: %.1f dBm\n",
                          evIn ? ">>> [ARRIVAL]  " : "<<< [DEPARTURE]",
                          nameBuf, mac, emaBuf);
        }
    }
};

void bleInit() {
    memset(devs, 0, sizeof(devs));
    NimBLEDevice::init("");

    scanner = NimBLEDevice::getScan();
    scanner->setAdvertisedDeviceCallbacks(new ScanCB(), true);
    scanner->setActiveScan(true);
    scanner->setInterval((uint16_t)(SCAN_INT_MS / 0.625));
    scanner->setWindow((uint16_t)(SCAN_WIN_MS / 0.625));
    scanner->setDuplicateFilter(false);
    scanner->setMaxResults(0);
}

void bleScanStep() {
    if (!scanner->isScanning()) {
        scanner->start(SCAN_SEC, false);
        scanner->clearResults();
    }
}

void bleCheckTimeout() {
    unsigned long now = millis();
    int inCount = 0;

    struct OutItem { char mac[18]; char name[24]; float rssi; };
    OutItem outList[MAX_DEVS];
    int outCount = 0;

    portENTER_CRITICAL(&devMux);
    for (int i = 0; i < MAX_DEVS; i++) {
        Device& d = devs[i];
        if (!d.active || !d.inRoom) continue;

        if (now - d.lastSeen > OUT_TIMEOUT_MS) {
            d.inRoom = false;
            snprintf(outList[outCount].mac, 18, "%s", d.mac);
            snprintf(outList[outCount].name, 24, "%s", d.name);
            outList[outCount].rssi = d.emaRssi;
            outCount++;
        } else {
            inCount++;
        }
    }
    portEXIT_CRITICAL(&devMux);

    for (int i = 0; i < outCount; i++) {
        Serial.printf("\n<<< [DEPARTURE - TIMEOUT] %-16s (%s)\n", outList[i].name, outList[i].mac);
        netPushEvent(outList[i].mac, outList[i].name, false, outList[i].rssi);
    }

    digitalWrite(LED_PIN, (inCount > 0) ? HIGH : LOW);
}

void blePrintStatus() {
    char buf[1024] = {0};
    int pos = 0;

    portENTER_CRITICAL(&devMux);
    pos += snprintf(buf + pos, sizeof(buf) - pos, "\n------ TRANG THAI PHONG ------\n");
    int count = 0;
    for (int i = 0; i < MAX_DEVS; i++) {
        Device& d = devs[i];
        if (d.active && d.inRoom) {
            count++;
            pos += snprintf(buf + pos, sizeof(buf) - pos,
                            " * %-14s | %s | Raw: %3d -> EMA: %5.1f dBm\n",
                            d.name, d.mac, d.rawRssi, d.emaRssi);
        }
    }
    if (count == 0) {
        pos += snprintf(buf + pos, sizeof(buf) - pos, " (Phong dang trong)\n");
    }
    pos += snprintf(buf + pos, sizeof(buf) - pos, "------------------------------\n");
    portEXIT_CRITICAL(&devMux);

    Serial.print(buf);
}