// C-Host 0.2.187, chost.light v1. Arduino-ESP32 3.3.12 + ArduinoJson 7.4.3.
// Fill in the three settings in a private copy. Never publish that copy.
#include <ArduinoJson.h>
#include <cstring>
#include <cstdint>

namespace light {
constexpr uint16_t port = 5017;
constexpr uint32_t maxId = 0x3fffffff;

struct Receiver {
    uint32_t boot = 0, previousBoot = 0, seq = 0;
    uint16_t senderPort = 0;
    int lastStage = 0;

    // Return 0 for an ignored packet. A duplicate only repeats the last reply.
    template<class Output>
    int receive(JsonObjectConst msg, uint16_t sourcePort, Output apply) {
        if (!sourcePort || msg["type"] != "chost.light" || msg["v"] != 1 ||
            !msg["boot"].is<uint32_t>() || !msg["seq"].is<uint32_t>()) return 0;
        const uint32_t b = msg["boot"], n = msg["seq"];
        const char* color = msg["color"] | "";
        if (!b || b > maxId || !n || n > maxId || b == previousBoot) return 0;
        if (strcmp(color, "prepare") && strcmp(color, "red") && strcmp(color, "yellow") &&
            strcmp(color, "green") && strcmp(color, "off")) return 0;
        if (b == boot) {
            if (n < seq) return 0;
            if (n == seq) return sourcePort == senderPort ? lastStage : 0;
        } else {
            previousBoot = boot;
            boot = b;
        }
        seq = n;
        senderPort = sourcePort;
        lastStage = apply(color) ? 3 : 4;
        return lastStage;
    }

    size_t reply(char* out, size_t capacity) const {
        JsonDocument ack;
        ack["type"] = "chost.ack";
        ack["v"] = 1;
        ack["boot"] = boot;
        ack["seq"] = seq;
        ack["stage"] = lastStage;
        if (!lastStage || ack.overflowed() || measureJson(ack) >= capacity) return 0;
        return serializeJson(ack, out, capacity);
    }
};
}

#ifdef ARDUINO
#include <WiFi.h>
#include <WiFiUdp.h>

constexpr char WIFI_NAME[] = "";
constexpr char WIFI_PASSWORD[] = "";
constexpr char CHOST_IPV4[] = "";  // IPv4 shown on the C-Host /track-light page
IPAddress hostIP, boundIP;
WiFiUDP udp;
light::Receiver receiver;
bool listening = false;

// Replace this function for a display or an LED matrix. Only return true
// once the local output has accepted the command. Do not start a timer on red.
bool showLight(const char* color) {
    Serial.println(color);
    if (!strcmp(color, "prepare")) return true;
#ifdef RGB_BUILTIN
    const bool yellow = !strcmp(color, "yellow");
    rgbLedWrite(RGB_BUILTIN, yellow || !strcmp(color, "red") ? 32 : 0,
               yellow || !strcmp(color, "green") ? 32 : 0, 0);
#endif
    return true;  // Serial monitor on boards without an addressable RGB LED.
}

void setup() {
    Serial.begin(115200);
    showLight("off");
    if (!*WIFI_NAME || !hostIP.fromString(CHOST_IPV4) || !uint32_t(hostIP)) {
        Serial.println("Set WIFI_NAME, WIFI_PASSWORD and CHOST_IPV4 in your local copy.");
        return;
    }
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
}

void loop() {
    if (!WiFi.isConnected() || WiFi.localIP() != boundIP) {
        if (listening) {
            udp.stop();
            listening = false;
            showLight("off");
        }
        if (!WiFi.isConnected()) { delay(100); return; }
    }
    if (!listening) {
        boundIP = WiFi.localIP();
        listening = udp.begin(boundIP, light::port);
        if (!listening) { delay(500); return; }
        Serial.print("Receiver IPv4: ");
        Serial.println(boundIP);
    }
    const int size = udp.parsePacket();
    if (size <= 0) { delay(1); return; }
    const IPAddress from = udp.remoteIP();
    const uint16_t sourcePort = udp.remotePort();
    char packet[192];
    if (from != hostIP || size >= int(sizeof packet)) { udp.clear(); return; }
    const int count = udp.read(packet, size);
    if (count != size || memchr(packet, 0, count)) return;
    JsonDocument msg;
    if (deserializeJson(msg, packet, count)) return;
    if (!receiver.receive(msg.as<JsonObjectConst>(), sourcePort, showLight)) return;
    char buf[128];
    const size_t length = receiver.reply(buf, sizeof buf);
    // Keep source port 5017 and reply to the actual sender port.
    if (length && udp.beginPacket(from, sourcePort)) {
        udp.write(reinterpret_cast<const uint8_t*>(buf), length);
        udp.endPacket();
    }
}
#endif
