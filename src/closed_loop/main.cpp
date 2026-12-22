// Closed-loop position control: motor + AS5600, tunable over serial
#include <Arduino.h>
#include <SimpleFOC.h>

const float GEAR_RATIO = 8.0;

BLDCMotor motor = BLDCMotor(7);                          // GM5208-24: 11 pole pairs
BLDCDriver3PWM driver = BLDCDriver3PWM(25, 26, 27, 14);   // SimpleFOC Mini
MagneticSensorI2C sensor = MagneticSensorI2C(AS5600_I2C); // SDA 21, SCL 22

Commander command = Commander(Serial);
void onMotor(char* cmd)  { command.motor(&motor, cmd); }  // full tuning: e.g. MVP0.3, MAP15
void onOutput(char* cmd) {                                 // O90 = move output to 90 deg
  float deg;
  command.scalar(&deg, cmd);
  motor.target = deg * PI / 180.0 * GEAR_RATIO;
  Serial.print("Moving to "); Serial.println(deg);   // ← add this

}

void setup() {
  Serial.begin(115200);
  SimpleFOCDebug::enable(&Serial);

  sensor.init();
  motor.linkSensor(&sensor);

  driver.voltage_power_supply = 12;
  driver.voltage_limit = 6;
  driver.init();
  motor.linkDriver(&driver);

  motor.torque_controller = TorqueControlType::voltage;    // no current sensing on the Mini
  motor.controller = MotionControlType::angle;

  // Starting gains (tune on the bench)
  motor.PID_velocity.P = 0.2;
  motor.PID_velocity.I = 20;
  motor.PID_velocity.D = 0;
  motor.LPF_velocity.Tf = 0.01;
  motor.P_angle.P = 20;

  motor.voltage_limit = 4;          // caps torque and current while testing
  motor.velocity_limit = 4;        // rad/s at the motor = 2.5 rad/s at the output
  motor.voltage_sensor_align = 3;   // voltage used during startup alignment

  motor.init();
  motor.initFOC();                  // motor twitches here: finds encoder direction and zero

  motor.target = motor.shaft_angle; // hold the current position, no jump at startup

  command.add('M', onMotor, "motor tuning");
  command.add('O', onOutput, "output angle [deg]");
  Serial.println("Closed-loop ready. O90 = output to 90 deg, O0 = back to 0");
}

void loop() {
  motor.loopFOC();
  motor.move();
  command.run();

  static uint32_t last = 0;
  if (millis() - last >= 20) {       // 50 Hz for Teleplot
    last = millis();
    Serial.print(">target_deg:"); Serial.println(motor.target * 180.0 / PI / GEAR_RATIO);
    Serial.print(">output_deg:"); Serial.println(motor.shaft_angle * 180.0 / PI / GEAR_RATIO);
    Serial.print(">Uq:");         Serial.println(motor.voltage.q);
  }
}