#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include "secrets.h"

const uint32_t JOIN_TIMEOUT_MS = 20000;
const uint16_t LISTEN_PORT = 5000;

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

// If a message has arrived, print who sent it and what it says.
void checkForMessage() {
  if (udp.parsePacket() == 0) return;  // nothing waiting

  char text[101];  // room for 100 letters, plus the 0 that marks the end of text in C++
  int length = udp.read(text, 100);
  text[length] = 0;
  udp.clear();  // throw away anything past 100 letters, or the next message can't get in

  Serial.printf("Message from %s: %s\n", udp.remoteIP().toString().c_str(), text);
}

void setup() {
  Serial.begin(115200);  // must match monitor_speed in platformio.ini
  WiFi.setAutoReconnect(false);  // the library only retries after some kinds of drop, so loop() does it
  joinWifi();
  udp.begin(LISTEN_PORT);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi dropped. Rejoining...");
    joinWifi();
  }

  checkForMessage();
  delay(100);
}
