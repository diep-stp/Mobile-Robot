

// #include <ESP32Servo.h>
#include <Servo.h>
#include <SoftwareSerial.h>
#include <DHT.h>
#include <DHT_U.h>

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
#define DHTPin 13
#define DHTType DHT11
DHT dht(DHTPin, DHTType);
SoftwareSerial ARDSerial(RXPin, TXPin);
Servo servoMotor;
float duration, distance = 0, lastDistance = 0, temp = dht.readTemperature(), hum = dht.readHumidity();
bool autoPilot = true;
int PWMSignal = 255;

// Thiết lập tốc độ quay của động cơ (bằng tín hiệu PWM)
void setPWM(int PWMSignal) {
  analogWrite(EN1, PWMSignal);
  analogWrite(EN2, PWMSignal);
}

// Hàm dừng di chuyển
void stop() {
  digitalWrite(RM1, LOW);
  digitalWrite(RM2, LOW);
  digitalWrite(LM1, LOW);
  digitalWrite(LM2, LOW);
}

// Hàm di chuyển tiến
void moveForward() {
  digitalWrite(RM1, LOW);
  digitalWrite(RM2, HIGH);
  digitalWrite(LM1, LOW);
  digitalWrite(LM2, HIGH);
}

// Hàm di chuyển lùi
void moveBackward() {
  digitalWrite(RM1, HIGH);
  digitalWrite(RM2, LOW);
  digitalWrite(LM1, HIGH);
  digitalWrite(LM2, LOW);
}

// Hàm rẽ trái
void turnLeft() {
  digitalWrite(RM1, LOW);
  digitalWrite(RM2, HIGH);
  digitalWrite(LM1, HIGH);
  digitalWrite(LM2, LOW);
}

// Hàm rẽ phải
void turnRight() {
  digitalWrite(RM1, HIGH);
  digitalWrite(RM2, LOW);
  digitalWrite(LM1, LOW);
  digitalWrite(LM2, HIGH);
}

// Hàm phát hiện vật cản
void detectObjectUS() {
  digitalWrite(trigPin, LOW); // Đảm bảo tín hiệu chân trigger của cảm biến ở mức thấp tần
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); // Thực hiện phát sóng siêu âm
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
}

// Hàm trả về khoảng cách
float getDistance() {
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
  pinMode(DHTPin, INPUT);
  servoMotor.attach(servoPin);
}

void loop() {
  // int reDelay = 0;
  float rightDistance;
  float leftDistance;
  String ARDData = ""; 

  if (isnan(hum) || isnan(temp)) {
  Serial.println(F("Failed to read from DHT sensor!"));
  }

  ARDData += String(hum) + "°C;" + String(temp) + "%RH";

  if(ARDSerial.available() != 0) {
    String ESPData = ARDSerial.readStringUntil('\n');
    // Serial.println(data);
    if(ESPData == "0") {
      autoPilot = false;
      Serial.println("Manual control");
    } else {
      autoPilot = true;
      Serial.println("Auto pilot");
    }
  }
  if(autoPilot == true) {
    servoMotor.write(90);
    detectObjectUS();
    distance = getDistance();
    if(distance != lastDistance) {
      lastDistance = distance;
      ARDData += ";" + String(lastDistance) + "cm";
    }
    delay(10);

    setPWM(PWMSignal);
    ARDData += ";" + String(PWMSignal);
    if(distance >= 60)
      moveForward();
    else {
      stop();
      servoMotor.write(0);
      detectObjectUS();
      rightDistance = getDistance();
      delay(500);
      servoMotor.write(180);
      detectObjectUS();
      leftDistance = getDistance();
      delay(500);
      servoMotor.write(90);
      moveBackward();
      delay(500);
      stop();
      if(rightDistance >= leftDistance) {
        while(distance != 0) {
          detectObjectUS();
          distance = getDistance();
          if(distance <= 60)
            turnRight();
          else if(distance > 60) {
            turnRight();
            // reDelay++;
            // if(reDelay == 3)
              break;
          }
        }
      } else {
        while(distance != 0) {
          detectObjectUS();
          distance = getDistance();
          if(distance <= 60)
            turnLeft();
          else if(distance > 60) {
            turnRight();
            // reDelay++;
            // if(reDelay == 3)
              break;
          }
        }
      }
    }
    ARDSerial.println(ARDData );
    ARDSerial.flush();
    delay(500);
  } else {
    detectObjectUS();
    distance = getDistance();
    if(distance != lastDistance) {
      lastDistance = distance;
      ARDSerial.println(String(lastDistance) + "cm");
      ARDSerial.flush();
    }
    delay(500);
  }
}