/**
 * WiFi AP + HTTP control receiver (Arduino)
 *
 * Creates AP with WebServer for browser control
 * and raw UDP for ground_station.py
 */

#pragma once

#include <WiFi.h>
#include <WiFiUdp.h>
#include "config.h"

// Control packet (10 bytes, little-endian) — for UDP ground station
struct __attribute__((packed)) CtrlPacket {
    uint8_t  header;      // 0xAA
    uint16_t throttle;    // 0-1000
    int16_t  roll;        // -500 to +500
    int16_t  pitch;       // -500 to +500
    int16_t  yaw;         // -500 to +500
    uint8_t  flags;       // bit 0: arm, bit 1: angle mode
};

struct CtrlState {
    float throttle = 0;   // 0.0 - 1.0
    float roll     = 0;   // -1.0 - +1.0
    float pitch    = 0;
    float yaw      = 0;
    bool  arm      = false;
    bool  angle_mode = true;
};

class WifiCtrl {
public:
    volatile uint32_t last_rx_ms = 0;

    bool begin() {
        WiFi.mode(WIFI_AP);
        WiFi.softAP(WIFI_SSID, WIFI_PASS, 6, 0, 4);

        delay(500);

        IPAddress ip = WiFi.softAPIP();
        Serial.printf("[WIFI] AP started: %s @ %s\n",
                      WIFI_SSID, ip.toString().c_str());

        udp.begin(UDP_PORT);
        last_rx_ms = millis();

        Serial.printf("[WIFI] UDP port %d\n", UDP_PORT);
        return true;
    }

    // Call ONLY from core 0 (Arduino loop)
    bool recv(CtrlState &state) {
        int len = udp.parsePacket();
        if (len != sizeof(CtrlPacket)) return false;

        CtrlPacket pkt;
        udp.read((uint8_t *)&pkt, sizeof(pkt));

        if (pkt.header != 0xAA) return false;

        state.throttle   = constrain(pkt.throttle / 1000.0f, 0.0f, 1.0f);
        state.roll       = constrain(pkt.roll     / 500.0f, -1.0f, 1.0f);
        state.pitch      = constrain(pkt.pitch    / 500.0f, -1.0f, 1.0f);
        state.yaw        = constrain(pkt.yaw      / 500.0f, -1.0f, 1.0f);
        state.arm        = (pkt.flags & 0x01) != 0;
        state.angle_mode = (pkt.flags & 0x02) != 0;

        last_rx_ms = millis();
        return true;
    }

    uint32_t rxAge() {
        return millis() - last_rx_ms;
    }

private:
    WiFiUDP udp;
};