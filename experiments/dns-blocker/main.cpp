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

// Names to block. Each entry also blocks everything under it, such as ads.doubleclick.net.
const char *BLOCKLIST[] = {
  "doubleclick.net",
  "googlesyndication.com",
  "googleadservices.com",
  "googletagservices.com",
  "google-analytics.com",
  "amazon-adsystem.com",
  "adnxs.com",
  "criteo.com",
  "criteo.net",
  "taboola.com",
  "outbrain.com",
  "pubmatic.com",
  "rubiconproject.com",
  "openx.net",
  "casalemedia.com",
  "scorecardresearch.com",
  "adsrvr.org",
  "moatads.com",
  "hotjar.com",
  "smartadserver.com",
};

// A note about a question we have passed to Quad9, so we can deal with the answer later.
struct Note {
  bool inUse;
  uint16_t ourId;           // the ID we gave it
  uint8_t theirId1;         // the ID it came with, which is two bytes
  uint8_t theirId2;
  IPAddress askedBy;
  uint16_t port;
  uint32_t askedAt;
  String name;              // only for the log
};
Note notes[32];

WiFiUDP udp;    // door 53, where questions arrive
WiFiUDP quad9;  // the door we talk to Quad9 through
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

// True if `name` is `entry` itself, or is under it (ads.doubleclick.net is under doubleclick.net).
bool matches(const char *name, const char *entry) {
  int extra = strlen(name) - strlen(entry);  // how many letters `name` has before the matching part
  if (extra < 0) return false;                                // shorter than the entry, so it can't match
  if (strcasecmp(name + extra, entry) != 0) return false;  // the ends differ (capitals don't matter)

  if (extra == 0 || name[extra - 1] == '.') return true;   
  return false;
}

bool isBlocked(const char *name) {
  for (const char *entry : BLOCKLIST) {
    if (matches(name, entry)) return true;
  }
  return false;
}

// Try the blocklist on names where we know the right result.
void selfCheck() {
  bool ok = isBlocked("doubleclick.net") && isBlocked("ads.doubleclick.net") && isBlocked("Ads.DoubleClick.net")
            && !isBlocked("notdoubleclick.net") && !isBlocked("github.com") && !isBlocked("net");
  Serial.println(ok ? "Blocklist self-check: OK" : "Blocklist self-check: FAILED");
}

// Turn the question in `message` into our own answer: 0.0.0.0 for IPv4, or "nothing found" for other types.
// Returns the answer's length.
int answerBlocked(uint8_t *message, int questionLength, int type) {
  uint8_t answers = (type == 1) ? 1 : 0;
  const uint8_t header[] = {0x81, 0x80, 0, 1, 0, answers, 0, 0, 0, 0};  // "this is an answer, no errors", then counts
  memcpy(message + 2, header, sizeof(header));  // starts at 2 to keep the question's ID
  if (answers == 0) return questionLength;

  const uint8_t address[] = {0xC0, DNS_HEADER_SIZE,  // the name: "same as the one at byte 12"
                             0, 1, 0, 1,             // an IPv4 address, for the internet
                             0, 0, 1, 0x2C,          // may be remembered for 300 seconds
                             0, 4, 0, 0, 0, 0};      // 4 bytes long: 0.0.0.0
  memcpy(message + questionLength, address, sizeof(address));
  return questionLength + sizeof(address);
}

// Find the note with this ID, or nullptr if there isn't one.
Note *findNote(uint16_t ourId) {
  for (Note &note : notes) {
    if (note.inUse && note.ourId == ourId) return &note;
  }
  return nullptr;
}

void sendReply(IPAddress to, uint16_t port, const uint8_t *message, int length) {
  udp.beginPacket(to, port);
  udp.write(message, length);
  udp.endPacket();
}

// Pass the question on to Quad9 and note down who asked. Doesn't wait for the answer.
void askQuad9(uint8_t *message, int length, const char *name) {
  Note *note = nullptr;
  for (Note &n : notes) {
    if (!n.inUse) note = &n;
  }
  if (note == nullptr) {
    Serial.printf("  Too many lookups waiting, so ignored %s\n", name);
    return;
  }

  uint16_t ourId;
  do {
    ourId = esp_random();
  } while (findNote(ourId) != nullptr);  // pick again if that ID is already in use

  *note = {true, ourId, message[0], message[1], udp.remoteIP(), udp.remotePort(), millis(), name};

  message[0] = ourId / 256;
  message[1] = ourId % 256;
  quad9.beginPacket(QUAD9, DNS_PORT);
  quad9.write(message, length);
  quad9.endPacket();
}

// If Quad9 has answered, find our note and send the answer to whoever asked. Returns true if something arrived.
bool checkForAnswer() {
  if (quad9.parsePacket() == 0) return false;

  uint8_t message[1460];
  int length = quad9.read(message, sizeof(message));
  quad9.clear();
  bool fromQuad9 = quad9.remoteIP() == QUAD9 && quad9.remotePort() == DNS_PORT;
  if (!fromQuad9 || length < DNS_HEADER_SIZE) return true;

  Note *note = findNote(message[0] * 256 + message[1]);
  if (note == nullptr) return true;  // too late: we already gave up on it

  message[0] = note->theirId1;  // put back the ID it came with
  message[1] = note->theirId2;
  sendReply(note->askedBy, note->port, message, length);
  note->inUse = false;
  return true;
}

// Free the notes of questions that Quad9 never answered.
void giveUpOnOldNotes() {
  for (Note &note : notes) {
    // YOUR TURN: if this note is in use and has waited too long, print its name and free it.
    if(note.inUse && millis() - note.askedAt > ANSWER_TIMEOUT_MS) {
      Serial.printf("  Quad9 never answered %s\n", note.name.c_str());
      note.inUse = false;
    }
  }
}

// If a lookup has arrived, print it, then answer it ourselves if it is blocked, or else ask Quad9.
// Returns true if something arrived.
bool checkForLookup() {
  if (udp.parsePacket() == 0) return false;

  uint8_t message[1460];  // the most the UDP library can hold, as answers are longer than questions
  int length = udp.read(message, sizeof(message));
  udp.clear();  // throw away anything that didn't fit, or the next message can't get in

  char name[256];
  int typeAt = readName(message, length, name, sizeof(name));  // the type is the two bytes after the name
  int questionLength = typeAt + 4;  // two bytes of type, then two we don't use
  if (typeAt == 0 || questionLength > length) {
    Serial.printf("Ignored a broken message from %s\n", udp.remoteIP().toString().c_str());
    return true;
  }

  int type = message[typeAt] * 256 + message[typeAt + 1];
  bool blocked = isBlocked(name);
  Serial.printf("Lookup from %s for %s (%s) %s\n", udp.remoteIP().toString().c_str(), name, describeType(type).c_str(),
                blocked ? "BLOCKED" : "allowed");
  lastLookupAt = millis();
  groupOpen = true;

  if (blocked) {
    int answerLength = answerBlocked(message, questionLength, type);
    sendReply(udp.remoteIP(), udp.remotePort(), message, answerLength);
  } else {
    askQuad9(message, length, name);
  }
  return true;
}

void setup() {
  Serial.setTxBufferSize(4096);  // lets printing carry on in the background, instead of holding us up
  Serial.begin(115200);  // must match monitor_speed in platformio.ini
  selfCheck();
  WiFi.setAutoReconnect(false);  // the library only retries after some kinds of drop, so loop() does it
  WiFi.setSleep(false);  // power saving switches the radio off for short moments, which delays every message
  joinWifi();
  udp.begin(DNS_PORT);
  quad9.begin(0);  // 0 means any free port
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi dropped. Rejoining...");
    joinWifi();
  }

  bool gotLookup = checkForLookup();
  bool gotAnswer = checkForAnswer();
  giveUpOnOldNotes();

  if (groupOpen && millis() - lastLookupAt > QUIET_MS) {
    Serial.println("-------");
    groupOpen = false;
  }
  if (!gotLookup && !gotAnswer) delay(1);  // only rest when there was nothing to do
}
