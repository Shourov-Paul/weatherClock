// --- Desk_Clock_UI.ino ---
#include "bitmaps.h" // Include custom icons
#include <Adafruit_AHTX0.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h> // Changed from WiFi.h to ESP8266WiFi.h
#include <NTPClient.h>
#include <TimeLib.h>
#include <WiFiUdp.h> // Required for NTPClient on ESP8266
#include <Wire.h>

// --- USER CONFIGURATION ---
const char *ssid = "YOUR WIFI NAME"; // *** REPLACE WITH YOUR WIFI NAME ***
const char *password =
    "YOUR WIFI PASSWORD"; // *** REPLACE WITH YOUR WIFI PASSWORD ***

// Time offset in seconds. Based on your timezone (UTC+6)
#define TIME_OFFSET_SECONDS 21600

// Define NTP Client to get time
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", TIME_OFFSET_SECONDS);

// --- HARDWARE CONFIGURATION ---
#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET -1    // Reset pin # (or -1 if sharing Arduino reset pin)

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_AHTX0 aht; // AHT20 sensor

// --- STRING TABLES ---
const char *monthNames[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                            "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
const char *dayNames[] = {
    "Sun",  "Mon", "Tue", "Wed",
    "Thus", "Fri", "Sat"}; // Spelled 'Thus' per your previous image

void setup() {
  Serial.begin(115200);

  // Explicitly initialize I2C pins for ESP8266
  // SDA = D2 (GPIO4), SCL = D1 (GPIO5)
  Wire.begin(4, 5);

  // Initialize Screen
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { // Address 0x3C for 128x64
    Serial.println(F("SSD1306 allocation failed"));
    for (;;)
      ; // Don't proceed, loop forever
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.display();

  // Initialize Sensor
  if (!aht.begin()) {
    Serial.println("Could not find AHT20 sensor! Check wiring.");
    display.setCursor(0, 0);
    display.setTextSize(1);
    display.print("AHT20 Sensor Error!");
    display.display();
    for (;;)
      ;
  }

  // Connect to WiFi
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.print("Connecting to:");
  display.setCursor(0, 10);
  display.print(ssid);
  display.display();

  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  timeClient.begin();
  delay(1000); // Wait for first time sync
  timeClient.update();
}

void loop() {
  timeClient.update(); // Fetch new time from server

  // Check connection status
  bool wifiConnected = (WiFi.status() == WL_CONNECTED);

  // Read AHT20 Sensor
  sensors_event_t humidity_event, temp_event;
  aht.getEvent(&humidity_event, &temp_event);

  float temp = temp_event.temperature;
  float humidity = humidity_event.relative_humidity;

  // Render the screen
  updateOLED(wifiConnected, temp, humidity);

  delay(1000); // Update every second
}

// Function to handle all screen rendering logic
void updateOLED(bool wifiStatus, float temp, float humidity) {
  display.clearDisplay();

  // --- 1. WiFi connection status dot (Top right corner) ---
  if (wifiStatus) {
    display.fillCircle(120, 5, 2,
                       SSD1306_WHITE); // Draw solid circle at (120, 5)
  }

  // --- 2. Main Time (Size 3, 12:01 format, small PM/AM) ---
  time_t t = timeClient.getEpochTime();

  int hour12 = hour(t) % 12;
  if (hour12 == 0)
    hour12 = 12;
  bool isPM = (hour(t) >= 12);

  String timeStr = (hour12 < 10 ? "0" : "") + String(hour12) + ":" +
                   (minute(t) < 10 ? "0" : "") + String(minute(t));

  display.setTextSize(3); // Large font
  // Set position to center the time string. Length is 5. Width per char is
  // 6*3=18. Total=5*18=90. Starting point X = (128-90)/2 = 19.
  display.setCursor(19, 15);
  display.print(timeStr);

  // Small PM/AM indication to the right
  display.setTextSize(1);
  display.setCursor(19 + 90 + 2, 20); // Just past the end of the time string
  display.print(isPM ? "PM" : "AM");

  // --- 3. Month, Date, Day (e.g., "Jan 01, Thus") ---
  String dateStr = String(monthNames[month(t) - 1]) + " " +
                   (day(t) < 10 ? "0" : "") + String(day(t)) + ", " +
                   String(dayNames[weekday(t) - 1]);

  display.setTextSize(1);
  // Set position to center the date string. This varies, let's just make it
  // look good. Average length is ~13 chars. Width=13*6=78. X center =
  // (128-78)/2 = 25.
  display.setCursor(25, 40);
  display.print(dateStr);

  // --- 4. Temperature (Celsius) and Humidity (%) ---

  // Temperature (°C)
  display.drawBitmap(2, 48, thermometer_bmp, 16, 16, SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(20, 52);
  display.print(temp, 1); // 1 decimal place for accuracy
  display.print("\xF7");  // Character code for degree symbol
  display.print("C");

  // Humidity (%)
  display.drawBitmap(73, 52, droplet_bmp, 8, 8, SSD1306_WHITE);
  display.setCursor(87, 52);
  display.print(humidity,
                0); // Humidity is often presented without decimal for ease.
  display.print("%");

  display.display();
}