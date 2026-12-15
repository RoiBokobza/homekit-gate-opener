#include "HomeSpan.h"

const int SERVO_PIN = 18;
const int REST = 90;    // calibrate
const int PRESS = 120;  // calibrate
const int HOLD_MS = 600;

void servoAngle(int a) {  // 50Hz, 16-bit; 500-2500us pulse
  ledcWrite(SERVO_PIN, (500 + a * 2000 / 180) * 65535L / 20000);
}

struct GateButton : Service::Switch {
  SpanCharacteristic *on = new Characteristic::On();
  unsigned long releasedAt = 0;

  // servo only gets a signal while pressing; idle = no current, no jitter
  boolean update() override {
    if (on->getNewVal()) {
      ledcAttach(SERVO_PIN, 50, 16);
      servoAngle(PRESS);
    }
    return true;
  }
  void loop() override {
    if (on->getVal() && on->timeVal() > HOLD_MS) {
      servoAngle(REST);
      on->setVal(false);
      releasedAt = millis();
    }
    if (releasedAt && millis() - releasedAt > 600) {
      ledcDetach(SERVO_PIN);
      pinMode(SERVO_PIN, OUTPUT);
      digitalWrite(SERVO_PIN, LOW);
      releasedAt = 0;
    }
  }
};

void setup() {
  Serial.begin(115200); delay(500);
  homeSpan.setLogLevel(1);
  homeSpan.setPairingCode("11122333");
  homeSpan.begin(Category::Switches, "Gate");
  new SpanAccessory();
  new Service::AccessoryInformation();
  new Characteristic::Identify();
  new GateButton();
}

void loop() { homeSpan.poll(); }
