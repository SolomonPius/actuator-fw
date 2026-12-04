// AS5600 encoder test: checks I2C wiring and magnet placement (no motor)
#include <Arduino.h>
#include <SimpleFOC.h>

MagneticSensorI2C sensor = MagneticSensorI2C(AS5600_I2C);

void setup() {
  Serial.begin(115200);
  delay(500);
  sensor.init();               // ESP32 default I2C: SDA = GPIO 21, SCL = GPIO 22
  Serial.println("AS5600 test ready. Turn the motor by hand.");
}

void loop() {
  sensor.update();             // read as often as possible to track full turns

  static uint32_t last = 0;
  if (millis() - last >= 20) { // print at 50 Hz for Teleplot
    last = millis();
    float motor_rad  = sensor.getAngle();               // cumulative, multi-turn
    float output_deg = motor_rad * 180.0 / PI / 8.0;    // after the 8:1 gearbox
    Serial.print(">motor_rad:");   Serial.println(motor_rad);
    Serial.print(">output_deg:");  Serial.println(output_deg);
    Serial.print(">velocity:");    Serial.println(sensor.getVelocity());
  }
}