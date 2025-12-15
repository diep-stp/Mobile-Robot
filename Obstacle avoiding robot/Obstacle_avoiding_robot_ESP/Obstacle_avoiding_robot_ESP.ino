#include <PubSubClient.h>
#include <WiFi.h>

#define RXPin 16
#define TXPin 17

// Khai báo tên và mật khẩu WiFi
const char* SSID = "Duy Khang - TOTOLINK";
const char* password = "0941570260";

// Khai báo khai báo địa chỉ và cổng liên kết cho giao thức MQTT
const char* mqtt_server = "broker.emqx.io";
const int mqtt_port = 1883;
// const char* mqtt_user = "emqx";
// const char* mqtt_pass = "public";

// Khai báo chủ đề (topic)
const char* robot_command_topic = "robot/r1/command";
const char* robot_mode_topic = "robot/r1/mode";
const char* obstackle_distance_topic = "robot/r1/distance";      // single
const char* robot_debug_topic = "robot/r1/debug";         // debug info
const char* robot_state_topic = "robot/r1/state";

WiFiClient ESPClient;
PubSubClient client(ESPClient);

bool autoPilot = true;
volatile int currentTime = 0, lastRetryTime = 0;
const int retryFrequency = 20000;

void connectToWiFi()
{
  int waitTime = 500;
  Serial.println("\nConnecting to " + String(SSID) + ":");
  WiFi.begin(SSID, password);
  while(WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    waitTime += 500;
    if(waitTime > 10000)
    {
      break;
    }
    delay(500);
  }
  if(waitTime > 10000)
  {
    Serial.println("\nConnection unsuccessful");
  }
  else
  {
    Serial.print("\nConnection successful, local IP address: ");
    Serial.println(WiFi.localIP());
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect("r1")) {
      Serial.println("connected");
      client.subscribe(robot_command_topic);
      client.subscribe(robot_mode_topic);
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

void mqttCallback(char* topic, byte* payload, unsigned int length){
  String msg;
  for(unsigned int i = 0; i < length; i++)
    msg += (char)payload[i];
  msg.trim();
  Serial.print("MQTT in [");
  Serial.print(topic);
  Serial.print("] ");
  Serial.println(msg);

  String t = String(topic);

  if(t == robot_mode_topic){
    // auto_on / auto_off
    if(msg == "Auto pilot")
    {
      Serial.println(">> Setting robot to: " + msg);
      autoPilot = true;
      Serial2.println(autoPilot); // gửi xuống UNO auto_on / auto_off
      Serial2.flush();
      delay(10);
      client.publish(robot_debug_topic, String("ESP32: Mode changed to " + msg).c_str());
    }
    else if(msg == "Manual control")
    {
      Serial.println(">> Setting robot to: " + msg);
      autoPilot = false;
      Serial2.println(autoPilot); // gửi xuống UNO auto_on / auto_off
      Serial2.flush();
      delay(10);
      client.publish(robot_debug_topic, String("ESP32: Mode changed to " + msg).c_str());
    }
    return;
  }

  if(t == robot_command_topic){
    Serial.print(">> Sending command to UNO: " + msg);
    Serial2.println(msg); // forward command
    Serial2.flush();
    delay(10);
    client.publish(robot_debug_topic, String("ESP32: Forwarded command " + msg).c_str());
    return;
  }
}

void setup() {
  Serial.begin(9600);
  Serial2.begin(9600, SERIAL_8N1, RXPin, TXPin);
  connectToWiFi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(mqttCallback);
  client.setBufferSize(512); // Tăng kích thước của buffer cho messages dài
}

void loop()
{
  // currentTime = millis();
  // if(WiFi.status() != WL_CONNECTED && currentTime - lastRetryTime >= retryFrequency)
  // {
  //   lastRetryTime = currentTime;
  //   connectToWiFi();
  // }

  if(!client.connected()) reconnect();
  client.loop();

  String data;
  Serial2.println(autoPilot);
  Serial2.flush();
  if(Serial2.available() != 0)
  {
    data = Serial2.readStringUntil('\n');
    Serial.println(data);
  }
  delay(500);
}
