#include <WiFi.h>
#include <ThingSpeak.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ------------------ DHT Setup ------------------
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ------------------ OLED Setup ------------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ------------------ WiFi & ThingSpeak ------------------
const char* ssid = "poco";
const char* password = "nikhila2001";

WiFiClient client;

unsigned long channelID = 3277451;
const char* apiKey = "03I63RAJD2TO7S5R";

// ------------------ Cold Storage Limits ------------------
float maxTemp = 10.0;      // Cold storage temperature limit
float maxHumidity = 80.0;  // Humidity limit

// Spoilage counter
int highTempCounter = 0;

void setup() {
  Serial.begin(115200);
  dht.begin();

  // OLED Start
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found");
    while(true);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);

  // WiFi Connect
  WiFi.begin(ssid, password);
  Serial.println("Connecting to WiFi...");
  
  while(WiFi.status() != WL_CONNECTED){
    delay(1000);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected!");
  ThingSpeak.begin(client);
}

void loop() {

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Sensor Error!");
    return;
  }

  // -------- Serial Monitor --------
  Serial.print("Temp: ");
  Serial.print(temperature);
  Serial.print(" C | Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  // -------- OLED Display --------
  display.clearDisplay();

  display.setCursor(0, 0);
  display.println("Cold Chain Monitor");

  display.setCursor(0, 15);
  display.print("Temp: ");
  display.print(temperature);
  display.println(" C");

  display.setCursor(0, 30);
  display.print("Humidity: ");
  display.print(humidity);
  display.println(" %");

  // -------- Alert Logic --------
  if (temperature > maxTemp) {
    display.setCursor(0, 45);
    display.println("ALERT: High Temp!");
    Serial.println("ALERT: Temperature Exceeded!");
    highTempCounter++;
  }

  if (humidity > maxHumidity) {
    display.setCursor(0, 55);
    display.println("ALERT: High Humidity!");
    Serial.println("ALERT: Humidity Exceeded!");
  }

  // -------- Spoilage Prediction --------
  if (highTempCounter >= 5) {  // 5 cycles (~10 min if delay 2 min)
    Serial.println("WARNING: Risk of Spoilage!");
    display.setCursor(0, 55);
    display.println("Risk of Spoilage!");
  }

  display.display();

  // -------- ThingSpeak Upload --------
  ThingSpeak.setField(1, temperature);
  ThingSpeak.setField(2, humidity);
  ThingSpeak.setField(3, highTempCounter);

  int status = ThingSpeak.writeFields(channelID, apiKey);

  if(status == 200){
    Serial.println("Data uploaded successfully");
  }
  else{
    Serial.println("Upload Failed");
  }

  delay(20000);   // ThingSpeak requires 15 sec minimum
}