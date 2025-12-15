const express = require('express');
const app = express();
const http = require('http').createServer(app);
const io = require('socket.io')(http, { cors: { origin: '*' } });
const mongoose = require('mongoose');
const mqtt = require('mqtt');
const cors = require('cors');
const bodyParser = require('body-parser');
const { read, readFile } = require('fs').promises;

// Connect to MongoDB
const PORT = process.env.PORT || 3000;
const URI = process.env.MONGO_URI || 'mongodb+srv://Khang:khangdb1@mobilerobot.oaigwlm.mongodb.net/?appName=MobileRobot';
async function connectToDatabase() {
   try {
      await mongoose.connect(URI);
      console.log('Successful connection to MongoDB');
   } catch (error) {
      console.error('Failed connection to MongoDB, error: ', error);
   }
}
connectToDatabase();

// Set up socket.io
io.on('connection', (socket) => {
   console.log('Connected to web client: ' + socket.id);
   socket.on('command', (command) => {
      console.log(command);
      // Here you can handle the command, e.g., publish to MQTT
      io.emit(command);
   });
});
// io.on('connection', (socket) => {
//   console.log('Web client connected', socket.id);

//   // client asks to send command
//   socket.on('cmd', ({ robotId, cmd }) => {
//     const topic = CMD_TOPIC_BASE(robotId);
//     mqttClient.publish(topic, cmd, { qos: 1 }, (err) => {
//       if (err) {
//         console.error('Publish error', err);
//         socket.emit('cmdStatus', { ok: false, err });
//       } else {
//         console.log(`Published ${cmd} to ${topic}`);
//         socket.emit('cmdStatus', { ok: true, topic, cmd });
//         // also log command
//         if (logsCollection) {
//           logsCollection.insertOne({ robotId, type: 'cmd', cmd, ts: new Date() }).catch(console.error);
//         }
//       }
//     });
//   });

//   socket.on('disconnect', () => console.log('Web client disconnected', socket.id));
// });

// --- Config (set env vars or replace strings) ---
// const MQTT_HOST = process.env.MQTT_HOST || 'broker.emqx.io';
// const MQTT_PORT = process.env.MQTT_PORT || 8083;
// const MQTT_USER = process.env.MQTT_USER || '';
// const MQTT_PASS = process.env.MQTT_PASS || '';

// const MONGO_URI = process.env.MONGO_URI || 'mongodb+srv://khang-db-user1:AceDB132546@cluster0.mongodb.net/robotdb?retryWrites=true&w=majority&appName=Cluster0';
// const PORT = process.env.PORT || 3000;

// // Topics pattern
// const TELEMETRY_TOPIC = 'robot/+/telemetry'; // + is wildcard for robot id
// const CMD_TOPIC_BASE = (id) => `robot/${id}/cmd`;



// app.use(cors());
// app.use(bodyParser.json());
// app.use(express.static('public')); // serve web UI from public/

// // --- MongoDB connect ---
// let logsCollection;
// MongoClient.connect(MONGO_URI, { useNewUrlParser: true, useUnifiedTopology: true })
// .then(client => {
//   console.log('Connected to MongoDB');
//   const db = client.db('robotdb');
//   logsCollection = db.collection('logs');
// })
// .catch(err => console.error('MongoDB connect error:', err));

// // --- MQTT connect ---
// const mqttUrl = `mqtt://${MQTT_HOST}:${MQTT_PORT}`;
// const mqttOptions = {
//   username: MQTT_USER,
//   password: MQTT_PASS,
//   reconnectPeriod: 2000
// };
// const mqttClient = mqtt.connect(mqttUrl, mqttOptions);

// mqttClient.on('connect', () => {
//   console.log('Connected to MQTT broker', mqttUrl);
//   mqttClient.subscribe(TELEMETRY_TOPIC, (err) => {
//     if (err) console.error('MQTT subscribe error', err);
//     else console.log('Subscribed to', TELEMETRY_TOPIC);
//   });
// });

// mqttClient.on('message', (topic, payload) => {
//   try {
//     const msg = payload.toString();
//     console.log('MQTT msg', topic, msg);
//     // Topic pattern: robot/{id}/telemetry
//     const parts = topic.split('/');
//     const robotId = parts[1] || 'unknown';
//     const data = {
//       robotId,
//       topic,
//       payload: JSON.parseSafe ? JSON.parse(msg) : tryParseJSON(msg),
//       ts: new Date()
//     };
//     // save to MongoDB
//     if (logsCollection) logsCollection.insertOne(data).catch(console.error);
//     // emit to web clients
//     io.emit('telemetry', data);
//   } catch (e) { console.error('MQTT message handler error', e); }
// });

// // Helper parse
// function tryParseJSON(s) {
//   try { return JSON.parse(s); } catch { return { text: s }; }
// }

// // --- Websocket (Socket.io) ---


// // Simple API: get recent logs
// app.get('/api/logs/:robotId', async (req, res) => {
//   const robotId = req.params.robotId;
//   const docs = await logsCollection.find({ robotId }).sort({ ts: -1 }).limit(200).toArray();
//   res.json(docs);
// });

// // Serve static UI
// app.get('/', (req, res) => res.sendFile(__dirname + '/public/index.html'));

app.get('/', async (req, res) => {
   res.send(await readFile('./index.html', 'utf8'));
});

http.listen(PORT, () => {
  console.log(`Server is running at http://localhost:${PORT}`);
});