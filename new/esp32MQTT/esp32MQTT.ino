
#include <WiFi.h>
#include <PubSubClient.h>

#define ESP32_UART_RX 16
#define ESP32_UART_TX 17

const char* ssid = "Duy Khang - TOTOLINK";
const char* password = "0941570260";

const char* mqtt_server = "169.254.104.84";
const int mqtt_port = 1883;

const char* TOPIC_CMD      = "robot/command";
const char* TOPIC_STATE    = "robot/state";
const char* TOPIC_MODE     = "robot/mode";
const char* TOPIC_DISTANCE = "robot/distance";      // single
const char* TOPIC_ALL_DIST = "robot/all_distance";  // CSV all 9
const char* TOPIC_DEBUG    = "robot/debug";         // debug info

WiFiClient espClient;
PubSubClient client(espClient);

bool robotSleep = false;

void setup_wifi(){
  Serial.println("\nKết nối WiFi...");
  WiFi.begin(ssid, password);
  while(WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(300);
  }
  Serial.print("\nWiFi OK, IP: ");
  Serial.println(WiFi.localIP());
}

void mqttCallback(char* topic, byte* payload, unsigned int length){
  String msg="";
  for(unsigned int i=0;i<length;i++) msg += (char)payload[i];
  msg.trim();
  Serial.print("MQTT in ["); Serial.print(topic); Serial.print("] "); Serial.println(msg);

  String t = String(topic);
  if(t == TOPIC_STATE){
    if(msg == "sleep"){
      robotSleep = true;
      Serial.println(">>> Sending SLEEP to UNO");
      Serial2.println("sleep");
      Serial2.flush(); // Đảm bảo gửi xong
      delay(10);
      client.publish(TOPIC_DEBUG, "ESP32: Sent sleep to UNO");
    } else if(msg == "wake"){
      robotSleep = false;
      Serial.println(">>> Sending WAKE to UNO");
      Serial2.println("wake");
      Serial2.flush();
      delay(10);
      client.publish(TOPIC_DEBUG, "ESP32: Sent wake to UNO");
    }
    return;
  }

  if(t == TOPIC_MODE){
    // auto_on / auto_off
    Serial.print(">>> Sending MODE to UNO: ");
    Serial.println(msg);
    Serial2.println(msg); // gửi xuống UNO auto_on / auto_off
    Serial2.flush();
    delay(10);
    client.publish(TOPIC_DEBUG, String("ESP32: Mode changed to " + msg).c_str());
    return;
  }

  if(t == TOPIC_CMD){
    if(robotSleep){
      Serial.println("Robot đang sleep → bỏ qua command");
      client.publish(TOPIC_DEBUG, "ESP32: Command ignored (sleep mode)");
      return;
    }
    Serial.print(">>> Sending CMD to UNO: ");
    Serial.println(msg);
    Serial2.println(msg); // forward command
    Serial2.flush();
    delay(10);
    client.publish(TOPIC_DEBUG, String("ESP32: Forwarded command " + msg).c_str());
    return;
  }
}

void reconnect(){
  while(!client.connected()){
    Serial.print("\nKết nối MQTT...");
    if(client.connect("ESP32Client")){
      Serial.println("OK");
      client.subscribe(TOPIC_CMD);
      client.subscribe(TOPIC_STATE);
      client.subscribe(TOPIC_MODE);
      client.publish(TOPIC_DEBUG, "ESP32: Connected to MQTT");
      client.publish(TOPIC_STATE, "online");
    } else {
      Serial.print("FAIL rc=");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

void setup(){
  Serial.begin(9600);
  Serial2.begin(9600, SERIAL_8N1, ESP32_UART_RX, ESP32_UART_TX);
  setup_wifi();
  Serial.print(WiFi.status());
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(mqttCallback);
  client.setBufferSize(512); // Tăng buffer size cho messages dài
}

void loop(){
  if(!WiFi.status() != WL_CONNECTED) reconnect();
  client.loop();

  // đọc Serial2 (UNO)
  while(Serial2.available()){
    String line = Serial2.readStringUntil('\n');
    line.trim();
    if(line.length() == 0) continue;
    
    Serial.print("UNO -> "); Serial.println(line);

    // Xử lý FRONT:xxx (khoảng cách phía trước)
    if(line.startsWith("FRONT:")){
      String distStr = line.substring(6);
      client.publish(TOPIC_DISTANCE, distStr.c_str());
      continue;
    }

    // Nếu định dạng ALL:xxx,yyy,...
    if(line.startsWith("ALL:")){
      String csv = line.substring(4);
      bool success = client.publish(TOPIC_ALL_DIST, csv.c_str());
      if(success){
        Serial.println("Published ALL_DIST: " + csv);
      } else {
        Serial.println("FAILED to publish ALL_DIST");
      }
      continue;
    }

    // Nếu numeric => single distance
    bool numeric = true;
    for(unsigned int i=0;i<line.length();i++){
      char c = line.charAt(i);
      if(!(isDigit(c) || c=='.' || c=='-')) { numeric = false; break; }
    }
    if(numeric){
      client.publish(TOPIC_DISTANCE, line.c_str());
    } else {
      // có thể là ACK từ UNO (SLEEP_OK, WAKE_OK, AUTO_ON_OK...)
      // KHÔNG publish lại vào MQTT để tránh spam log
      Serial.print("UNO ACK: "); Serial.println(line);
    }
  }
  
  // Thêm delay nhỏ để giảm tải CPU
  delay(10);
}