#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include "secrets.h"

const uint32_t JOIN_TIMEOUT_MS = 20000;
const uint16_t DNS_PORT = 53;
const int DNS_HEADER_SIZE = 12;  // the housekeeping bytes before the name
const IPAddress QUAD9(9, 9, 9, 9);
const uint32_t ANSWER_TIMEOUT_MS = 1000;
const uint32_t QUIET_MS = 2000;  // no lookups for this long ends a group in the log

WiFiUDP udp;
uint32_t lastLookupAt = 0;
bool groupOpen = false;  // true from the first lookup until the ------- line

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

// Copy the name out of a DNS message, adding the dots.
// Returns the position just after the name, or 0 if the message is broken.
int readName(const uint8_t *message, int length, char *name, int nameSize) {
  int pos = DNS_HEADER_SIZE;  // where we are in the message
  int used = 0;               // how much of the name we have so far

  while (true) {
    if (pos >= length) return 0;  // the message stopped before its end marker
    int partLength = message[pos++];
    if (partLength == 0) break;  // the end marker

    if (partLength > 63) return 0;                   // the most DNS allows
    if (pos + partLength > length) return 0;         // claims more letters than are left
    if (used + partLength + 2 > nameSize) return 0;  // no room for a dot, the letters and the final 0

    if (used > 0) name[used++] = '.';  // a dot before every part except the first
    for (int i = 0; i < partLength; i++) {
      uint8_t c = message[pos++];
      name[used++] = (isalnum(c) || c == '-' || c == '_') ? c : '?';  // so odd characters can't mess up the log
    }
  }

  name[used] = 0;  // marks the end of text in C++
  return pos;
}

// Say in plain English what kind of answer a lookup wants.
String describeType(int type) {
  switch (type) {
    case 1: return "IPv4 address";
    case 28: return "IPv6 address";
    case 12: return "device name";
    case 65: return "HTTPS details";
    default: return "type " + String(type);
  }
}

// Ask Quad9 the question in `message`, and replace it with the answer.
// Returns the answer's length, or 0 if no answer came in time.
int askQuad9(uint8_t *message, int length, int messageSize) {
  uint8_t id1 = message[0];  // the question's ID number is its first two bytes
  uint8_t id2 = message[1];

  WiFiUDP quad9;
  quad9.begin(0);  // 0 means any free port. A new one each time, so late answers find nobody listening
  quad9.beginPacket(QUAD9, DNS_PORT);
  quad9.write(message, length);
  quad9.endPacket();

  uint32_t askedAt = millis();
  while (millis() - askedAt < ANSWER_TIMEOUT_MS) {
    if (quad9.parsePacket() > 0) {
      int answerLength = quad9.read(message, messageSize);
      quad9.clear();
      bool fromQuad9 = quad9.remoteIP() == QUAD9 && quad9.remotePort() == DNS_PORT;
      bool sameId = answerLength >= DNS_HEADER_SIZE && message[0] == id1 && message[1] == id2;
      if (fromQuad9 && sameId) return answerLength;
    }
    delay(1);
  }
  return 0;
}

// If a lookup has arrived, print it, ask Quad9, and send the answer back.
void checkForLookup() {
  if (udp.parsePacket() == 0) return;  // nothing waiting

  uint8_t message[1460];  // the most the UDP library can hold, as answers are longer than questions
  int length = udp.read(message, sizeof(message));
  udp.clear();  // throw away anything that didn't fit, or the next message can't get in

  char name[256];
  int typeAt = readName(message, length, name, sizeof(name));  // the type is the two bytes after the name
  if (typeAt == 0 || typeAt + 2 > length) {
    Serial.printf("Ignored a broken message from %s\n", udp.remoteIP().toString().c_str());
    return;
  }

  int type = message[typeAt] * 256 + message[typeAt + 1];
  Serial.printf("Lookup from %s for %s (%s)\n", udp.remoteIP().toString().c_str(), name, describeType(type).c_str());
  lastLookupAt = millis();
  groupOpen = true;

  int answerLength = askQuad9(message, length, sizeof(message));
  if (answerLength == 0) {
    Serial.println("  No answer from Quad9 in time");
    return;
  }

  udp.beginPacket(udp.remoteIP(), udp.remotePort());
  udp.write(message, answerLength);
  udp.endPacket();
}

void setup() {
  Serial.begin(115200);  // must match monitor_speed in platformio.ini
  WiFi.setAutoReconnect(false);  // the library only retries after some kinds of drop, so loop() does it
  WiFi.setSleep(false);  // power saving switches the radio off for short moments, which delays every message
  joinWifi();
  udp.begin(DNS_PORT);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi dropped. Rejoining...");
    joinWifi();
  }

  checkForLookup();

  if (groupOpen && millis() - lastLookupAt > QUIET_MS) {
    Serial.println("-------");
    groupOpen = false;
  }
  delay(1);
}
