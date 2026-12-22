#include <Arduino.h>
#include <esp_flash.h>

// setup() runs once each time the board powers up or resets.
void setup() {
  Serial.begin(115200);  // must match monitor_speed in platformio.ini
}

// loop() runs over and over, so the report shows up whenever you open the monitor.
void loop() {
  uint32_t flashBytes = 0;
  bool flashOk = esp_flash_get_physical_size(NULL, &flashBytes) == ESP_OK;

  Serial.println("\n=== Hello from your ESP32! ===");
  Serial.printf("Chip:       %s (revision %d)\n", ESP.getChipModel(), ESP.getChipRevision());
  Serial.printf("CPU:        %d core(s) at %lu MHz\n", ESP.getChipCores(), ESP.getCpuFreqMHz());
  if (flashOk) {
    Serial.printf("Flash:      %lu MB\n", flashBytes / (1024 * 1024));
  } else {
    Serial.println("Flash:      could not read size");
  }
  Serial.printf("Free RAM:   %lu of %lu KB\n", ESP.getFreeHeap() / 1024, ESP.getHeapSize() / 1024);
  Serial.printf("This app:   %lu KB\n", ESP.getSketchSize() / 1024);
  Serial.printf("ESP-IDF:    %s\n", ESP.getSdkVersion());
  Serial.printf("Uptime:     %lu seconds\n", millis() / 1000);

  delay(5000);
}
