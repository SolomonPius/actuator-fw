// Open-loop spin test: checks wiring, driver and motor (no encoder)
#include <Arduino.h>
#include <SimpleFOC.h>

// GM5208-24: 24N22P -> 11 pole pairs
BLDCMotor motor = BLDCMotor(11);
// SimpleFOC Mini: IN1, IN2, IN3, EN
BLDCDriver3PWM driver = BLDCDriver3PWM(25, 26, 27, 14);

Commander command = Commander(Serial);
void onTarget(char* cmd) { command.scalar(&motor.target, cmd); }
void onLimit(char* cmd)  { command.scalar(&motor.voltage_limit, cmd); }

void setup() {
  Serial.begin(115200);
  SimpleFOCDebug::enable(&Serial);

  driver.voltage_power_supply = 12;  // 12 V adapter
  driver.voltage_limit = 6;
  driver.init();
  motor.linkDriver(&driver);

  motor.voltage_limit = 3;           // low current: safe, motor stays cool
  motor.controller = MotionControlType::velocity_openloop;
  motor.init();

  motor.target = 2;                  // rad/s at the motor
  command.add('T', onTarget, "target velocity [rad/s]");
  command.add('L', onLimit, "voltage limit [V]");
  Serial.println("Open-loop ready. T5 = 5 rad/s, T-5 = reverse, T0 = stop, L4 = 4 V limit");
}

void loop() {
  motor.move();
  command.run();
}