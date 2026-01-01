/**********************************************************************************
 *  Arduino Uno Water Level Indicator using AJ-SR04M, OLED & Relay
 *  Auto Mode with Button & LED (LOW-level relay)
 **********************************************************************************/

#include <Adafruit_SSD1306.h>
#include <Wire.h>

// Sensor and relay pins
#define TRIG_PIN    4      // AJ-SR04M Trigger
#define ECHO_PIN    5      // AJ-SR04M Echo
#define RELAY_PIN   6      // Relay Control (LOW-level trigger)
#define BUTTON_PIN  7      // Button to toggle Auto Mode
#define LED_PIN     8      // LED for Auto Mode

// Distance calibration (cm)
int emptyTankDistance = 93;
int fullTankDistance  = 20;
#define SOUND_SPEED 0.0343

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

bool autoMode = false;
bool buttonState = HIGH;
bool lastButtonReading = HIGH;
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50;

int waterLevelPer;

//------------------ Measure Distance ------------------
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(20);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 60000);
  if (duration == 0) return -1;
  return (duration * SOUND_SPEED) / 2.0;
}

//------------------ Update OLED Display ------------------
void displayInfo() {
  display.clearDisplay();

  // Top center: title
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds("Water Level Monitor", 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 0);
  display.println("Water Level Monitor");

  // Middle center: water %
  display.setTextSize(3);
  String percentText = (waterLevelPer >= 0) ? String(waterLevelPer) + "%" : "No Echo";
  display.getTextBounds(percentText, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 20);
  display.println(percentText);

  // Bottom left: Pump
  display.setTextSize(1);
  display.setCursor(0, SCREEN_HEIGHT - 10);
  display.print("Pump: ");
  display.println(digitalRead(RELAY_PIN) == LOW ? "ON" : "OFF");

  // Bottom right: Auto Mode
  String autoText = "Auto: ";
  autoText += autoMode ? "ON" : "OFF";
  display.getTextBounds(autoText, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(SCREEN_WIDTH - w, SCREEN_HEIGHT - 10);
  display.println(autoText);

  display.display();
}

//------------------ Read Water Level ------------------
void readWaterLevel() {
  float dist = getDistance();
  if (dist < 0) waterLevelPer = -1;
  else {
    if (dist > emptyTankDistance) dist = emptyTankDistance;
    if (dist < fullTankDistance) dist = fullTankDistance;
    waterLevelPer = map((int)dist, emptyTankDistance, fullTankDistance, 0, 100);
  }

  // Auto mode relay (LOW-level trigger)
  if (autoMode && waterLevelPer >= 0) {
    if (waterLevelPer <= 10) digitalWrite(RELAY_PIN, LOW);    // Turn ON relay
    else if (waterLevelPer >= 100) digitalWrite(RELAY_PIN, HIGH); // Turn OFF relay
  } else {
    digitalWrite(RELAY_PIN, HIGH); // Ensure relay off when auto mode is off
  }

  displayInfo();

  // Serial debug
  Serial.print("Water Level: ");
  if (waterLevelPer >= 0) Serial.print(waterLevelPer);
  else Serial.print("No Echo");
  Serial.print("% | Pump: "); Serial.print(digitalRead(RELAY_PIN) == LOW ? "ON" : "OFF");
  Serial.print(" | Auto Mode: "); Serial.println(autoMode ? "ON" : "OFF");
}

//------------------ Setup ------------------
void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH); // Start OFF (LOW-level trigger)

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 init failed");
    while (true);
  }

  display.clearDisplay();
  display.setCursor(10,25);
  display.setTextSize(1);
  display.println("Initializing...");
  display.display();
}

//------------------ Loop ------------------
void loop() {
  unsigned long currentMillis = millis();
  int reading = digitalRead(BUTTON_PIN);

  // Debounce & toggle auto mode
  if (reading != lastButtonReading) {
    lastDebounceTime = currentMillis;
  }

  if ((currentMillis - lastDebounceTime) > debounceDelay) {
    if (reading == LOW && buttonState == HIGH) {
      autoMode = !autoMode;
      digitalWrite(LED_PIN, autoMode ? HIGH : LOW);
      Serial.print("Auto Mode toggled: "); Serial.println(autoMode ? "ON" : "OFF");
    }
    buttonState = reading; // update stable button state
  }

  lastButtonReading = reading;

  readWaterLevel();
  delay(200); // Short delay for responsiveness
}
