// #include <ESP32Servo.h>
#include <Servo.h>

Servo servoMotor;
float duration, distance = 0, lastDistance = 0;
#define servoPin 10
#define echoPin 9
#define trigPin 8
#define LM1 2
#define LM2 4
#define RM1 6
#define RM2 7
#define EN1 3
#define EN2 5

void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  pinMode(echoPin, INPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(RM1, OUTPUT);
  pinMode(RM2, OUTPUT);
  pinMode(LM1, OUTPUT);
  pinMode(LM2, OUTPUT);
  pinMode(EN1, OUTPUT);
  pinMode(EN2, OUTPUT);
  servoMotor.attach(servoPin);
}

void setRPM()
{
  digitalWrite(EN1, 100);
  digitalWrite(EN2, 100);
}

void stop()
{
  digitalWrite(RM1, LOW);
  digitalWrite(RM2, LOW);
  digitalWrite(LM1, LOW);
  digitalWrite(LM2, LOW);
}

void moveForward()
{
  digitalWrite(RM1, HIGH);
  digitalWrite(RM2, LOW);
  digitalWrite(LM1, HIGH);
  digitalWrite(LM2, LOW);
}

void detectObjectUS()
{
  digitalWrite(trigPin, LOW); // Đảm bảo tín hiệu chân trigger của cảm biến ở mức thấp tần
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); // Thực hiện phát sóng siêu âm
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
}

float getDistance()
{
  float duration = pulseIn(echoPin, HIGH); // Thu lại thời gian phát và thu sóng siêu âm
  float distance = (duration * 0.034) / 2; // Công thức tính khoảng cách giữa cảm biến và vật cản
  return distance;
}

void loop() {
  servoMotor.write(90);
  detectObjectUS();
  distance = getDistance();
  if(distance != lastDistance)
  {
    lastDistance = distance;
    Serial.println(String(lastDistance) + "cm");
  }
  delay(10);

  setRPM();
  if(distance > 30)
    moveForward();
  else
  {
    stop();
    servoMotor.write(0);
    delay(500);
    servoMotor.write(180);
    delay(500);
    servoMotor.write(90);
  }
  delay(500);
}
