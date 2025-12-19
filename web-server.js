const express = require ('express');
const app = express ();
const http = require ('http').createServer (app);
const io = require ('socket.io') (http, { cors: { origin: '*' } });
const mongoose = require ('mongoose');
const mqtt = require ('mqtt');
const cors = require ('cors');
const bodyParser = require ('body-parser');
const { proto } = require ('once');
const { read, readFile } = require ('fs').promises;

// ---Database setup---
// Connection info
let logsCollection; // Logs collection variable
const url = 'mongodb+srv://Khang:khangdb1@mobilerobot.oaigwlm.mongodb.net/?'
 + 'appName=MobileRobot'; // Database URL

// Async function to connect to MongoDB
async function connectToDatabase() {
   try {
      await mongoose.connect(url); // wait for connection to MongoDB
      console.log('Successful connection to MongoDB');
   } catch(error) {
      console.error('Failed connection to MongoDB, error: ', error);
   }
}
connectToDatabase(); // Call function
// ------

// ---MQTT setup---
// Client info
const clientId = "client" + Math.random ().toString (16).substring (2, 8) // Randomly generated client ID (required for connection)
// const username = 'client1' // Client username (optional)
// const password = 'client1' // Client password (optional)

// Connect to EMQX's public MQTT broker
const mqttMethod = 'mqtt'
const mqttAddress = 'broker.emqx.io'
const mqttPort = '1883'
const mqttUrl = `${mqttMethod}://${mqttAddress}:${mqttPort}`;
const mqttClient = mqtt.connect (mqttUrl, {
  clientId,
//   username,
//   password,
});

// Topics pattern
const telemetry = 'robot/+/telemetry'; // "+" is wildcard for robot id
// const robotID = 'r001'
const CMD_TOPIC_BASE = (id) => `robot/${id}/command`;

// MQTT connection callback
mqttClient.on ('connect', () => {
   console.log ('Connected to MQTT broker at mqtt://broker.emqx.io:1883');
   // Subscribe to telemetry topic
   mqttClient.subscribe (telemetry, { qos: 1 }, (err) => {
      if (err) {
         console.error ('MQTT subscribe error', err);
      } else {
         console.log ('Subscribed to', telemetry);
      }
   });
});

// MQTT error callback
mqttClient.on ('error', (err) => {
   console.error ('MQTT connection error:', err);
   mqttClient.end ();
});

// MQTT reconnection callback
mqttClient.on ('reconnect', () => {
   console.log ('Reconnecting to MQTT broker...');
});

// MQTT message callback
mqttClient.on ('message', (topic, payload) => {
   try {
      const msg = payload.toString ();
      console.log ('MQTT msg', topic, msg);
      // Topic pattern: robot/{id}/telemetry
      const parts = topic.split('/');
      const robotId = parts[1] || 'unknown';
      const data = {
         robotId,
         topic,
         payload: JSON.parseSafe ? JSON.parse(msg) : tryParseJSON(msg),
         ts: new Date()
      };
      // save to MongoDB
      if (logsCollection) logsCollection.insertOne(data).catch(console.error);
      // emit to web clients
      io.emit ('telemetry', data);
   } catch (e) { console.error('MQTT message handler error', e); }
});

// Set up socket.io
io.on ('connection', (socket) => {
   console.log ('Connected to web client: ' + socket.id);
   socket.on ('command', ({robotID, command}) => {
      const topic = CMD_TOPIC_BASE(robotID);
      mqttClient.publish(topic, command, { qos: 1 }, (err) => {
         if (err) {
            console.error('Publish error', err);
            socket.emit('cmdStatus', { ok: false, err });
         } else {
            console.log(`Published ${command} to ${topic}`);
            socket.emit('cmdStatus', { ok: true, topic, cmd });
            // also log command
            if (logsCollection) {
               logsCollection.insertOne({ robotId, type: 'command', command, ts: new Date() }).catch(console.error);
            }
         }
      }
   )});
   socket.on('disconnect', () => console.log('Web client disconnected', socket.id));
});

// --- Websocket (Socket.io) ---

// Simple API: get recent logs
app.get('/api/logs/:robotId', async (req, res) => {
  const robotId = req.params.robotId;
  const docs = await logsCollection.find({ robotId }).sort({ ts: -1 }).limit(200).toArray();
  res.json(docs);
});

app.use(cors());
app.use(bodyParser.json());
app.use(express.static('public')); // serve web UI from public/


// Helper parse
function tryParseJSON(s) {
  try { return JSON.parse(s); } catch { return { text: s }; }
}

// Serve static UI
app.get('/', async (req, res) => {
   res.send(await readFile('./index.html', 'utf8'));
});

const port = "3000";
http.listen(port, () => {
  console.log(`Server is running at http://localhost:${port}`);
});