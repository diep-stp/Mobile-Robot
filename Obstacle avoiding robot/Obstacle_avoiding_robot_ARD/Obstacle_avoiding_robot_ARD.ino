// #include <ESP32Servo.h>
#include <Servo.h>
#include <SoftwareSerial.h>

#define servoPin 10
#define echoPin 9
#define trigPin 8
#define RM1 2
#define RM2 4
#define LM1 6
#define LM2 7
#define EN1 3
#define EN2 5
#define RXPin 11
#define TXPin 12
SoftwareSerial ARDSerial(RXPin, TXPin);
Servo servoMotor;
float duration, distance = 0, lastDistance = 0;
bool autoPilot = true;

void setRPM()
{
  analogWrite(EN1, 255);
  analogWrite(EN2, 255);
}

void stop() // Hàm dừng di chuyển
{
  digitalWrite(RM1, LOW);
  digitalWrite(RM2, LOW);
  digitalWrite(LM1, LOW);
  digitalWrite(LM2, LOW);
}

void moveForward() // Hàm di chuyển tiến
{
  digitalWrite(RM1, LOW);
  digitalWrite(RM2, HIGH);
  digitalWrite(LM1, LOW);
  digitalWrite(LM2, HIGH);
}

void moveBackward() // Hàm di chuyển lùi
{
  digitalWrite(RM1, HIGH);
  digitalWrite(RM2, LOW);
  digitalWrite(LM1, HIGH);
  digitalWrite(LM2, LOW);
}

void turnLeft()
{
  digitalWrite(RM1, LOW);
  digitalWrite(RM2, HIGH);
  digitalWrite(LM1, HIGH);
  digitalWrite(LM2, LOW);
}

void turnRight()
{
  digitalWrite(RM1, HIGH);
  digitalWrite(RM2, LOW);
  digitalWrite(LM1, LOW);
  digitalWrite(LM2, HIGH);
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



void setup() {
  Serial.begin(9600);
  ARDSerial.begin(9600);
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

void loop() {
  if(ARDSerial.available() != 0)
  {
    String data = ARDSerial.readStringUntil('\n');
    // Serial.println(data);
    autoPilot = data;
  }

  if(autoPilot == true)
  {
    servoMotor.write(90);
    detectObjectUS();
    distance = getDistance();
    if(distance != lastDistance)
    {
      lastDistance = distance;
      ARDSerial.println(String(lastDistance) + "cm");
      ARDSerial.flush();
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
      turnLeft();
    }
    delay(500);
  }
  else
  {
    detectObjectUS();
    distance = getDistance();
    if(distance != lastDistance)
    {
      lastDistance = distance;
      ARDSerial.println(String(lastDistance) + "cm");
      ARDSerial.flush();
    }
    delay(500);
  }
}