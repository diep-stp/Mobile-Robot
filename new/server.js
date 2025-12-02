// server.js (Node 14+)
const express = require('express');
const http = require('http');
const socketIo = require('socket.io');
const mqtt = require('mqtt');
const path = require('path');

const app = express();
const server = http.createServer(app);
const io = socketIo(server);

app.use(express.static(path.join(__dirname, 'public')));

// ✅ SỬA: Dùng cùng địa chỉ với ESP32
const MQTT_URL = 'mqtt://192.168.1.101:1883';
const mqttClient = mqtt.connect(MQTT_URL);

mqttClient.on('connect', () => {
  console.log('✅ Kết nối MQTT thành công:', MQTT_URL);
  
  // Subscribe tất cả topics cần thiết
  mqttClient.subscribe('robot/all_distance', (err) => {
    if(err) console.error('❌ Subscribe robot/all_distance failed:', err);
    else console.log('✅ Subscribed: robot/all_distance');
  });
  
  mqttClient.subscribe('robot/distance', (err) => {
    if(err) console.error('❌ Subscribe robot/distance failed:', err);
    else console.log('✅ Subscribed: robot/distance');
  });
  
  mqttClient.subscribe('robot/state', (err) => {
    if(err) console.error('❌ Subscribe robot/state failed:', err);
    else console.log('✅ Subscribed: robot/state');
  });
  
  mqttClient.subscribe('robot/mode', (err) => {
    if(err) console.error('❌ Subscribe robot/mode failed:', err);
    else console.log('✅ Subscribed: robot/mode');
  });
  
  mqttClient.subscribe('robot/debug', (err) => {
    if(err) console.error('❌ Subscribe robot/debug failed:', err);
    else console.log('✅ Subscribed: robot/debug');
  });
});

mqttClient.on('error', (err) => {
  console.error('❌ MQTT Error:', err);
});

mqttClient.on('offline', () => {
  console.log('⚠️ MQTT Offline');
});

mqttClient.on('reconnect', () => {
  console.log('🔄 MQTT Reconnecting...');
});

mqttClient.on('message', (topic, msgBuf) => {
  const msg = msgBuf.toString();
  console.log('📨 MQTT [' + topic + ']:', msg);
  
  // Phát tới tất cả web clients
  io.emit('mqtt', { topic, message: msg });
});

// socket.io: từ web -> publish MQTT
io.on('connection', (socket) => {
  console.log('🌐 Web client connected:', socket.id);

  socket.on('publish_cmd', (cmd) => {
    console.log('📤 Publish command:', cmd);
    mqttClient.publish('robot/command', cmd);
  });

  socket.on('publish_state', (state) => {
    console.log('📤 Publish state:', state);
    mqttClient.publish('robot/state', state);
  });

  socket.on('publish_mode', (mode) => {
    console.log('📤 Publish mode:', mode);
    mqttClient.publish('robot/mode', mode);
  });

  socket.on('disconnect', () => {
    console.log('🔌 Web client disconnected:', socket.id);
  });
});

const PORT = 3000;
server.listen(PORT, '0.0.0.0', () => {
  console.log('🚀 Server running on http://0.0.0.0:' + PORT);
  console.log('📱 Access from phone: http://<your-pc-ip>:' + PORT);
});