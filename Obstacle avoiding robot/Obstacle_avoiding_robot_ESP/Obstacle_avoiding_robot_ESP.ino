#include <PubSubClient.h>
#include <WiFi.h>

#define RXPin 16
#define TXPin 17

// Khai báo tên và mật khẩu WiFi
const char* SSID = "Duy Khang - TOTOLINK";
const char* password = "0941570260";

// Khai báo khai báo địa chỉ và cổng liên kết cho giao thức MQTT
const char* mqtt_server = "169.254.104.84";
const int mqtt_port = 1883;

// Khai báo chủ đề (topic)
const char* robt_cmd_topic = "robot/command";
const char* robt_mode_topic = "robot/mode";
const char* obst_dst_topic = "robot/distance";      // single
// const char* TOPIC_ALL_DIST = "robot/all_distance";  // CSV all 9
// const char* TOPIC_DEBUG    = "robot/debug";         // debug info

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
    Serial.println("\nConnection unsuccessful, retry in 5s");
  }
  else
  {
    Serial.print("\nConnection successful, local IP address: ");
    Serial.println(WiFi.localIP());
  }
}

void setup() {
  Serial.begin(9600);
  Serial2.begin(9600, SERIAL_8N1, RXPin, TXPin);
  connectToWiFi();
  Serial.println(WiFi.status());
}

void loop()
{
  
  Serial.println(currentTime);
  if(WiFi.status() != WL_CONNECTED && currentTime - lastRetryTime >= retryFrequency)
  {
    lastRetryTime = currentTime;
    connectToWiFi();
  }
  currentTime = millis();

  String data;
  Serial2.println(autoPilot);
  Serial2.flush();
  if(Serial2.available() != 0)
  {
    data = Serial2.readStringUntil('\n');
    Serial.println(data);
  }
  client.publish(robt_mode_topic, data.c_str());
  delay(500);
}
