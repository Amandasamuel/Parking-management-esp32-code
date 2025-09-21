#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <MFRC522.h>

// WiFi credentials
const char* ssid = "Tinibu4+";
const char* password = "thankGod";

// RFID pins
#define SS_PIN 4
#define RST_PIN 5
MFRC522 mfrc522(SS_PIN, RST_PIN);

// API endpoint for entry
const char* entryURL = "https://vqbuwqvjlcxsvbakrwwk.supabase.co/functions/v1/parking-entry";
const char* apiKey   = "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6InZxYnV3cXZqbGN4c3ZiYWtyd3drIiwicm9sZSI6ImFub24iLCJpYXQiOjE3NTY4MTIwMTksImV4cCI6MjA3MjM4ODAxOX0.fVwqJZCpfHtj-8SMc40p3fsNu0Srp3GvaMLlA0W4GkY";

void setup() {
  Serial.begin(115200);

  // Initialize RFID
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println("RFID Reader initialized");

  // Connect to WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  Serial.println("Connected to WiFi");
}

void loop() {
  // Check for new RFID card
  if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) {
    delay(100);
    return;
  }

  // Read card UID
  String cardUID = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    cardUID += String(mfrc522.uid.uidByte[i], HEX);
  }
  cardUID.toUpperCase();

  Serial.println("Card detected: " + cardUID);

  // Always log as ENTRY
  makeAPICall(entryURL, cardUID);

  // Stop reading current card
  mfrc522.PICC_HaltA();
  delay(2000); // Prevent multiple reads
}

void makeAPICall(const char* url, String cardUID) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(url);

    // Set headers
    http.addHeader("Content-Type", "application/json");
    http.addHeader("apikey", apiKey);
    http.addHeader("Authorization", "Bearer " + String(apiKey));

    // Create JSON payload
    DynamicJsonDocument doc(256);
    doc["card_uid"] = cardUID;

    String jsonString;
    serializeJson(doc, jsonString);

    Serial.println("Making ENTRY request for card: " + cardUID);

    // Make POST request
    int httpResponseCode = http.POST(jsonString);

    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.println("Response Code: " + String(httpResponseCode));
      Serial.println("Response: " + response);
    } else {
      Serial.println("HTTP Error: " + String(httpResponseCode));
    }

    http.end();
  } else {
    Serial.println("WiFi not connected");
  }
}
