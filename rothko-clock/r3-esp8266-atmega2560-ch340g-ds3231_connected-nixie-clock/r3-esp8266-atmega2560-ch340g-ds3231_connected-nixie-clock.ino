#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include <ESP8266WebServer.h>
#include <time.h>

// ⚠️ CONFIGURE YOUR WIFI CREDENTIALS HERE
// DO NOT COMMIT REAL CREDENTIALS TO VERSION CONTROL
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

ESP8266WebServer server(80);

// UART to Mega2560
#define MEGA_SERIAL Serial

// Timezone offset (PST = UTC -8 hours)
const long utcOffsetSeconds = -8 * 3600;

// -------------------- Setup --------------------

void setup() {
  Serial.begin(115200);       // UART to Mega
  delay(100);

  Serial.println("ESP8266 booting...");

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // NTP setup
  configTime(utcOffsetSeconds, 0, "pool.ntp.org", "time.nist.gov");

  // HTTP endpoints
  server.on("/status", handleStatus);
  server.on("/sync", handleSync);
  server.begin();
  Serial.println("HTTP server started");
}

// -------------------- Main loop --------------------

void loop() {
  server.handleClient();
}

// -------------------- Handlers --------------------

void handleStatus() {
  MEGA_SERIAL.println("GET_STATUS");
  delay(100);

  String response = "";
  while (MEGA_SERIAL.available()) {
    response += MEGA_SERIAL.readStringUntil('\n');
  }

  server.send(200, "text/plain", response);
}

void handleSync() {
  time_t now = time(nullptr);
  struct tm* t = localtime(&now);

  char cmd[64];
  snprintf(cmd, sizeof(cmd), "SET_TIME %04d %02d %02d %02d %02d %02d",
           t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
           t->tm_hour, t->tm_min, t->tm_sec);

  MEGA_SERIAL.println(cmd);
  delay(100);

  String response = "";
  while (MEGA_SERIAL.available()) {
    response += MEGA_SERIAL.readStringUntil('\n');
  }

  server.send(200, "text/plain", "Time synced: " + String(cmd) + "\n" + response);
}
