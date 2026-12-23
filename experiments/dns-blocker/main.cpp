#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include "secrets.h"

const uint32_t JOIN_TIMEOUT_MS = 20000;
const uint16_t DNS_PORT = 53;
const int DNS_HEADER_SIZE = 12;  // the housekeeping bytes before the name

WiFiUDP udp;

// Try to join the Wi-Fi, giving up after JOIN_TIMEOUT_MS.
void joinWifi() {
  Serial.printf("\nJoining %s ", WIFI_NAME);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);

  uint32_t startedAt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startedAt < JOIN_TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nConnected. My address is %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\nCould not join. Check the name and password in secrets.h, and that it is 2.4 GHz.");
  }
}

// Copy the name out of a DNS message, adding the dots. Returns false if the message is broken.
bool readName(const uint8_t *message, int length, char *name, int nameSize) {
  int pos = DNS_HEADER_SIZE;  // where we are in the message
  int used = 0;               // how much of the name we have so far

  while (true) {
    if (pos >= length) return false;  // the message stopped before its end marker
    int partLength = message[pos++];
    if (partLength == 0) break;  // the end marker

    if (partLength > 63) return false;                   // the most DNS allows
    if (pos + partLength > length) return false;         // claims more letters than are left
    if (used + partLength + 2 > nameSize) return false;  // no room for a dot, the letters and the final 0

    if (used > 0) name[used++] = '.';  // a dot before every part except the first
    for (int i = 0; i < partLength; i++) {
      uint8_t c = message[pos++];
      name[used++] = (isalnum(c) || c == '-' || c == '_') ? c : '?';  // so odd characters can't mess up the log
    }
  }

  name[used] = 0;  // marks the end of text in C++
  return true;
}

// If a lookup has arrived, print who asked and for which name.
void checkForLookup() {
  if (udp.parsePacket() == 0) return;  // nothing waiting

  uint8_t message[512];
  int length = udp.read(message, sizeof(message));
  udp.clear();  // throw away anything that didn't fit, or the next message can't get in

  char name[256];
  if (!readName(message, length, name, sizeof(name))) {
    Serial.printf("Ignored a broken message from %s\n", udp.remoteIP().toString().c_str());
    return;
  }

  Serial.printf("Lookup from %s for %s\n", udp.remoteIP().toString().c_str(), name);
}

void setup() {
  Serial.begin(115200);  // must match monitor_speed in platformio.ini
  WiFi.setAutoReconnect(false);  // the library only retries after some kinds of drop, so loop() does it
  joinWifi();
  udp.begin(DNS_PORT);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi dropped. Rejoining...");
    joinWifi();
  }

  checkForLookup();
  delay(100);
}
