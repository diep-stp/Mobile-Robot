#include <PubSubClient.h>
#include <WiFi.h>

#define RXPin 16
#define TXPin 17

// Khai báo tên và mật khẩu WiFi
const char* SSID = "Duy Khang - TOTOLINK";
const char* password = "0941570260";

// const char* SSID = "FIT_DTN";
// const char* password = "fit@123456";

// const char* SSID = "Phuc Long";
// const char* password = "";

// Khai báo khai báo địa chỉ và cổng liên kết cho giao thức MQTT
const char *mqttBroker = "broker.emqx.io";  // EMQX broker endpoint
const int mqttPort = 1883;  // MQTT port (TCP)
const char *clientId = "r001";
const char *mqttUsername = "";  // MQTT username for authentication
const char *mqttPassword = "";  // MQTT password for authentication


// Khai báo chủ đề (topic)
const char* robot_command_topic = "robot/r001/command";
const char* robot_mode_topic = "robot/r001/mode";
const char* robot_speed_topic = "robot/r001/speed";      // single
const char* robot_humidity_topic = "robot/r001/humidity";
const char* robot_temperature_topic = "robot/r001/temperature";
const char* robot_debug_topic = "robot/r001/debug";         // debug info
const char* robot_state_topic = "robot/r001/state";

WiFiClient ESPClient;
PubSubClient client(ESPClient);

bool autoPilot = false;
int PWMSignal = 128;
float hum;
float temp;
volatile int currentTime = 0, lastRetryTime = 0;
const int retryFrequency = 20000;

void connectToWiFi() {
  int waitTime = 500;
  Serial.println("\nConnecting to " + String(SSID) + ":");
  WiFi.begin(SSID, password);
  while(WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    waitTime += 500;
    if(waitTime > 10000)
      break;
    delay(500);
  }
  if(waitTime > 10000) {
    Serial.println("\nConnection unsuccessful");
  } else {
    Serial.print("\nConnection successful, local IP address: ");
    Serial.println(WiFi.localIP());
  }
}

void connectToBroker() {
  while (!client.connected()) {
    Serial.printf("Attempting MQTT connection as %s...\n", clientId);
    if (client.connect(clientId)) {
      Serial.println("connected");
      client.subscribe(robot_command_topic);
      client.subscribe(robot_mode_topic);
      client.subscribe(robot_speed_topic);
      client.publish(robot_humidity_topic, "");
      client.publish(robot_temperature_topic, "");
      client.publish(robot_debug_topic, "ESP32: Connected to MQTT");
      client.publish(robot_state_topic, "online");
    } else {
      Serial.print("FAIL rc=");
      Serial.println(client.state());
      Serial.println(" try again in 2 seconds");
      delay(2000);
    }
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for(unsigned int i = 0; i < length; i++)
    msg += (char)payload[i];
  msg.trim();
  Serial.printf("MQTT [%s]: %s\n", topic, msg.c_str());

  String t = String(topic);

  if(t == robot_mode_topic) {

    // auto_on / auto_off
    if(msg == "auto") {
      Serial.println(">> Setting robot to: " + msg);
      autoPilot = true;
    } else if(msg == "manual") {
      Serial.println(">> Setting robot to: " + msg);
      autoPilot = false;
    }
    Serial2.println(autoPilot); // gửi xuống UNO auto_on / auto_off
    Serial2.flush();
    client.publish(robot_debug_topic, String("ESP32: Mode changed to " + msg).c_str());
    return;
  }

  if(t == robot_speed_topic) {
    Serial.println(">> Setting motor's PWM signal to: " + msg);
  }

  if(t == robot_command_topic) {
    Serial.println(">> Sending command to UNO: " + msg);
    Serial2.println(msg); // Gửi lệnh đến cho ARD
    Serial2.flush();
    client.publish(robot_debug_topic, String("ESP32: Forwarded command " + msg).c_str());
    return;
  }
}

String getValue(String data, char separator, int index){
  int found = 0;
  int strIndex[] = { 0, -1 };
  int maxIndex = data.length() - 1;

  for (int i = 0; i <= maxIndex && found <= index; i++) {
      if (data.charAt(i) == separator || i == maxIndex) {
          found++;
          strIndex[0] = strIndex[1] + 1;
          strIndex[1] = (i == maxIndex) ? i+1 : i;
      }
  }
  return found > index ? data.substring(strIndex[0], strIndex[1]) : "";
}

void setup() {
  Serial.begin(9600);
  Serial2.begin(9600, SERIAL_8N1, RXPin, TXPin);
  connectToWiFi();
  client.setServer(mqttBroker, mqttPort);
  client.setCallback(mqttCallback);
  // client.setBufferSize(512); // Tăng kích thước của buffer cho messages dài
  connectToBroker();
}

void loop()
{
  currentTime = millis();
  

  if(!client.connected()) {
    if(WiFi.status() != WL_CONNECTED && currentTime - lastRetryTime >= retryFrequency) {
      lastRetryTime = currentTime;
      connectToWiFi();
    }
    connectToBroker();
  }
  client.loop();

  String ARDData;
  // bool stateChange = false;
  if(!autoPilot) {
    Serial2.println(autoPilot);
    Serial2.flush();
  }
  
  if(Serial2.available() != 0) {
    ARDData = Serial2.readStringUntil('\n');
    ARDData.trim();
    Serial.println(ARDData);
    String hum = getValue(ARDData, ';', 0);
    String temp = getValue(ARDData, ';', 1);
    String PWM = getValue(ARDData, ';', 3);
    client.publish(robot_humidity_topic, hum.c_str());
    client.publish(robot_temperature_topic, temp.c_str());
    client.publish(robot_speed_topic, PWM.c_str());
  }
  delay(500);

  //  if (Serial2.available() > 0) {
  //   String ARDData = Serial2.readStringUntil('\n');
  //   ARDData.trim();

  //   if (ARDData.length() > 0) {
  //     // Giả sử Arduino gửi: "30.5;70;15" (Temp;Humi;Dist)
  //     // Tạo chuỗi JSON đơn giản để Server không bị lỗi Parse
  //     String jsonPayload = "{\"raw\":\"" + ARDData + "\"}"; 
  //     client.publish("robot/r001/telemetry", jsonPayload.c_str());
      
  //     // Hoặc tách ra nếu bạn muốn chuyên nghiệp hơn
  //     // String temp = getValue(ARDData, ';', 0);
  //     // client.publish(robot_temperature_topic, temp.c_str());
  //   }
  // }
}
