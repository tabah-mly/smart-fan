#include <Adafruit_AHTX0.h>
#include <Arduino.h>
#include <IRrecv.h>
#include <IRremoteESP8266.h>
#include <IRutils.h>
#include <Wire.h>

#define IR_PIN 15

#define RELAY_LOW 25
#define RELAY_MED 26
#define RELAY_HIGH 27

Adafruit_AHTX0 aht;

IRrecv irrecv(IR_PIN);
decode_results results;

bool autoMode = true;
int fanSpeed = 0; // 0 Off 1 Low 2 Med 3 High

void setFanSpeed(int speed) {
  digitalWrite(RELAY_LOW, LOW);
  digitalWrite(RELAY_MED, LOW);
  digitalWrite(RELAY_HIGH, LOW);

  switch (speed) {
  case 1:
    digitalWrite(RELAY_LOW, HIGH);
    break;

  case 2:
    digitalWrite(RELAY_MED, HIGH);
    break;

  case 3:
    digitalWrite(RELAY_HIGH, HIGH);
    break;
  }

  fanSpeed = speed;
}

void autoControl(float temp) {
  if (temp < 26) {
    setFanSpeed(0);
  } else if (temp < 29) {
    setFanSpeed(1);
  } else if (temp < 32) {
    setFanSpeed(2);
  } else {
    setFanSpeed(3);
  }
}

void handleRemote() {
  if (!irrecv.decode(&results))
    return;

  uint64_t code = results.value;

  switch (code) {
  case 0xFFA25D: // Power
    autoMode = !autoMode;
    break;

  case 0xFF629D: // 1
    autoMode = false;
    setFanSpeed(1);
    break;

  case 0xFFE21D: // 2
    autoMode = false;
    setFanSpeed(2);
    break;

  case 0xFF22DD: // 3
    autoMode = false;
    setFanSpeed(3);
    break;

  case 0xFF02FD: // OFF
    autoMode = false;
    setFanSpeed(0);
    break;
  }

  irrecv.resume();
}

void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);

  if (!aht.begin()) {
    Serial.println("AHT10 not found");
    while (true)
      ;
  }

  pinMode(RELAY_LOW, OUTPUT);
  pinMode(RELAY_MED, OUTPUT);
  pinMode(RELAY_HIGH, OUTPUT);

  setFanSpeed(0);

  irrecv.enableIRIn();

  Serial.println("Ready");
}

void loop() {
  // Get IR Values
  // if (irrecv.decode(&results)) {
  //   Serial.println(resultToHexidecimal(&results));
  //   irrecv.resume();
  // }

  sensors_event_t humidity, temperature;

  aht.getEvent(&humidity, &temperature);

  if (autoMode) {
    autoControl(temperature.temperature);
  }

  handleRemote();

  Serial.print("Temp : ");
  Serial.print(temperature.temperature);
  Serial.print(" C");

  Serial.print("  Hum : ");
  Serial.print(humidity.relative_humidity);
  Serial.print("%");

  Serial.print("  Speed : ");
  Serial.println(fanSpeed);

  delay(1000);
}