// teste_servo_topo.ino
#include <ESP32Servo.h>

const int PIN_SERVO_TOPO = 23;   // GPIO23
Servo servoTopo;

void setup() {
  Serial.begin(115200);
  servoTopo.setPeriodHertz(50);
  int resultado = servoTopo.attach(PIN_SERVO_TOPO);
  Serial.print("attach no pino ");
  Serial.print(PIN_SERVO_TOPO);
  Serial.print(" -> ");
  Serial.println(resultado);
}

void loop() {
  Serial.println("75");
  servoTopo.write(75);
  delay(2000);

  Serial.println("parado (90)");
  servoTopo.write(90);
  delay(2000);

  Serial.println("105");
  servoTopo.write(105);
  delay(2000);

  Serial.println("parado (90)");
  servoTopo.write(90);
  delay(2000);
}
