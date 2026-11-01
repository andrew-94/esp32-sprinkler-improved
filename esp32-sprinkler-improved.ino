#include <WiFi.h>
#include <esp_wifi.h>
#include <cstdint>
#include "hunter.h"

uint8_t newMAC[] = {0x02, 0x11, 0x22, 0x33, 0x44, 0x55};

const char *ssid = "Netgear24";
const char *password = "t69177v2h";

WiFiServer server(80);

void setup() {
  pinMode(HUNTER_PIN, OUTPUT);
  WiFi.mode(WIFI_STA);                       // initializes the Wi-Fi driver
  esp_wifi_set_mac(WIFI_IF_STA, newMAC);
  WiFi.begin(ssid, password);
  WiFi.setSleep(false);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  server.begin();
}

void loop() {
  WiFiClient client = server.accept();

  if (client) {

    uint8_t zone = 0;
    uint32_t window = 0;
    unsigned long lastData = millis();

    // Read bytes until ASCII '1111', '2222', '3333', '4444', or 'stop' is found in HTTP GET request. Otherwise, break when the buffer becomes empty and no match is found.
    while (true) {
      if ( client.available() ) {
        uint8_t c = client.read();
        window <<= 8;
        window |= c;
        switch(window) {
          case 0x31313131: zone = 1; break;
          case 0x32323232: zone = 2; break;
          case 0x33333333: zone = 3; break;
          case 0x34343434: zone = 4; break;
          case 0x73746F70: zone = 255; break;   // 0x73746F70 = 'stop' (lowercase)
        }
        if (window == 0x0D0A0D0A) {  // "\r\n\r\n" = end of request
          break;
        }
        lastData = millis();
      }
      else if (!client.connected()) {
        break;                            // closed AND drained (Python case)
      }
      else if ((millis() - lastData) > 2000) {
        break;                            // idle too long on open conn (curl case)
      }
    }

    client.print("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 3\r\nConnection: close\r\n\r\nOK\n");
    client.stop();

    // Stop the sprinkler
    if (zone == 255) {
      for (uint8_t z = 1; z <= 4; z++) {
        HunterStop(z);
        delay(100);
      }
    }
    // Start the sprinkler
    else if (zone) {
      HunterStart(zone, 1);
    }

  }
}
