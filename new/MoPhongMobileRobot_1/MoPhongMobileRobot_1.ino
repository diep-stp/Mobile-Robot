  #include <Wire.h>
  #include <LiquidCrystal_I2C.h>
  #include <Servo.h>
  #include <SoftwareSerial.h>
  #include <IRremote.hpp>
  SoftwareSerial BTSerial(12, 13); //t,r
  #define in1 2
  #define in2 4
  #define ena 3
  #define in3 5
  #define in4 6
  #define enb 10
  #define echoPin 7
  #define trigPin 8
  #define num_angel 9
  #define center_angel 4
  #define MAX_DISTANCE 400
#define IR_RECEIVE_PIN 11
char dieu_khien;
bool autoMode = false; 

  unsigned char sensorAngle[num_angel] = {50, 60, 70, 80, 90, 100, 110, 120, 130};
  unsigned int distance[num_angel];
  unsigned long lastMoveTime = 0;
  unsigned char index = 0;
  Servo myservo;
  LiquidCrystal_I2C lcd(0x3F, 20, 4);

  void setup() {
    Serial.begin(9600);
    pinMode(in1, OUTPUT);
    pinMode(in2, OUTPUT);
    pinMode(ena, OUTPUT);
    pinMode(in3, OUTPUT);
    pinMode(in4, OUTPUT);
    pinMode(enb, OUTPUT);

    myservo.attach(9);
    pinMode(echoPin,INPUT);
    pinMode(trigPin,OUTPUT);
    BTSerial.begin(9600);
    myservo.write(90);
    IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
    Serial.println("IR Receiver sẵn sàng. Nhấn nút trên remote..."); //?
  }  
void loop() {
  if (IrReceiver.decode()) {
    uint32_t code = IrReceiver.decodedIRData.decodedRawData;
    if (code == 0x0) {
      IrReceiver.resume();
      return;
    }
    Serial.print("Mã HEX: 0x");
    Serial.println(code, HEX);
    switch (code) {
      case 0xE718FF00:  // Tiến
        tien();
        break;
      case 0xAD52FF00:  // Lùi
        lui();
        break;
      case 0xF708FF00:  // Rẽ trái
        tienTrai();
        break;
      case 0xA55AFF00:  // Rẽ phải
        tienPhai();
        break;
      case 0xE31CFF00:  // Dừng
        stopMotors();
        break;
      case 0xBA45FF00:  // Dừng
       autoMode = !autoMode;
        Serial.print("Chế độ: "); Serial.println(autoMode ? "TỰ ĐỘNG" : "THỦ CÔNG");
        if (!autoMode) stopMotors();
        break;
    }
    IrReceiver.resume();
  }
  if (BTSerial.available()) {
    dieu_khien = BTSerial.read();
    BTSerial.println(dieu_khien);
    Serial.print("Bluetooth nhận: ");
    Serial.println(dieu_khien);
    switch (dieu_khien) {
      case 'F': tien(); break;
      case 'B': lui(); break;
      case 'L': tienTrai(); break;
      case 'R': tienPhai(); break;
      case 'H': luiPhai(); break;
      case 'J': luiTrai(); break;
      case 'S': autoMode = false; stopMotors(); break;
      case 'W':
        if(autoMode==false){
           autoMode = true;
            break;           
        }
        else {
          autoMode = false;  
          break;
        }
      case 'w':
        autoMode = false;
        stopMotors(); // dừng lại ngay khi vào chế độ manual
        break;
    }
  }
  if (autoMode) {
    autoMoving();
  }
}
  int readDistance(){
    digitalWrite(trigPin,LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin,HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin,LOW);

    unsigned long duration =   pulseIn(echoPin,HIGH,300000UL);
    if(duration == 0 ) return MAX_DISTANCE;
    float distance = (float)(duration * 0.0343)/2;
    return distance;
  }
  void autoMoving(){
      myservo.write(sensorAngle[index]);
      delay(150);
      distance[index] = readDistance();
      index++;
      if(index >= num_angel){
        myservo.write(sensorAngle[center_angel]);
        delay(500);
        DecideAndMove();
        index = 0;
        delay(1000);
        stopMotors();
      }
  }
  void DecideAndMove(){
    bool closeLeft = 0;
    bool closeRight = 0;
    for(unsigned char i = 0; i < center_angel;i++){
      if(distance[i] < 30){
        closeLeft = 1;
        break;
      }
    }
    for(unsigned char i = center_angel; i < num_angel; i++){
      if(distance[i] < 30){
        closeRight = 1;
        break;
      }
    }
    if(closeLeft == 1 && closeRight == 1){
        lcd.setCursor(0,3);
        lcd.print("Phat hien vat can !");
        luiTrai();
    }
    else if(closeLeft == 0 && closeRight == 1){
      tienTrai();
      lcd.setCursor(0,3);
      lcd.print("Vat can o ben phai !");
    }
    else if(closeLeft == 1 && closeRight == 0 ){
      tienPhai();
      lcd.setCursor(0,3);
      lcd.print("Vat can o ben trai !");
    }
    else{
        lcd.setCursor(0,3);
        lcd.print("Khong co vat can");
        tien();
      }
  }
  void tien() {
  analogWrite(ena, 255);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);

  analogWrite(enb, 255);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
  Serial.println("Status: Tien");
}
void phanh() {
  digitalWrite(in1, HIGH);
  digitalWrite(in2, HIGH);
  analogWrite(ena, 255);

  digitalWrite(in3, HIGH);
  digitalWrite(in4, HIGH);
  analogWrite(enb, 255);
  Serial.println("Status: Phanh");
}

void tienTrai() {
  analogWrite(ena, 255);
  digitalWrite(in2, LOW);
  digitalWrite(in1, HIGH);

  analogWrite(enb, 250);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
  Serial.println("Status: Tien Trai");
}

void tienPhai() {
  analogWrite(ena, 0);
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);

  analogWrite(enb, 255);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
  Serial.println("Status: Tien Phai");
}

void lui() {
  analogWrite(ena, 255);
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);

  analogWrite(enb, 255);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
  Serial.println("Status: Lui");
}
void luiTrai() {
  analogWrite(ena, 126);
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);

  analogWrite(enb, 255);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
  Serial.println("Status: Lui trai");
}
void luiPhai() {
  analogWrite(ena, 255);
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);

  analogWrite(enb, 126);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
  Serial.println("Status: Lui phai");
}
void stopMotors() {
  phanh(); 
  delay(1000);
  digitalWrite(in1, LOW);   // Tắt động cơ ngay
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
}
 