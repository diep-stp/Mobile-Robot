// ---Included dependencies---
require ('dotenv').config (); // Include .env file
const express = require ('express');
const app = express ();
const http = require ('http').createServer (app);
const io = require ('socket.io') (http, { cors: { origin: '*' } });
const mongoose = require ('mongoose');
const connectToDatabase = require('./database') // Include 'connectToDatabase' function from 'database.js'
const Telemetry = require('./schemas/Telemetry'); // Include 'Telemetry' schema from 'Telemetry.js'
const mqtt = require ('mqtt');
const cors = require ('cors');
const bodyParser = require ('body-parser');
const { read, readFile } = require ('fs').promises;
// ------

app.use (cors ()); // Enable CORS (Cross-Origin Resource Sharing) 
app.use (bodyParser.json ()); // Enable content parsing of JSON files
// app.use(express.static('public')); // Serve web UI from public
connectToDatabase (); // Call function to connect to database (MongoDB)
let logsCollection; // Logs collection variable

// Function to parse JSON files
function tryParseJSON (str) {
  try { return JSON.parse (str); } catch { return { text: str }; }
}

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
const robotID = 'r001'
const telemetry = `robot/${robotID}/telemetry`;
const robot_humidity_topic = `robot/${robotID}/humidity`;
const robot_temperature_topic = `robot/${robotID}/temperature`;

const CMD_TOPIC_BASE = (id) => `robot/${id}/command`;

// function CMD_TOPIC_BASE (id) {
//    `robot/${id}/command`;
// }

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
   // Subscribe to humidity topic
   mqttClient.subscribe (robot_humidity_topic, { qos: 1 } , (err) => {
      if (err) {
         console.error ('MQTT subscribe error', err);
      } else {
         console.log ('Subscribed to', robot_humidity_topic);
      }
   });
   // Subscribe to temperature topic
   mqttClient.subscribe (robot_temperature_topic, { qos: 1 }, (err) => {
      if (err) {
         console.error ('MQTT subscribe error', err);
      } else {
         console.log ('Subscribed to', robot_temperature_topic);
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
 
      // Create telemetry data object
      const data = new Telemetry({
         "robotID": robotId,
         "logtime": new Date(),
         "topic": topic,
         "payload": tryParseJSON(msg)
      });
      console.log('Telemetry data:', data);

      // Save data to MongoDB
      const logsCollection = mongoose.connection.collection('telemetries');
      logsCollection.insertOne(data).catch(console.error);

      // Emit to web clients
      io.emit ('Telemetry', data);
   } catch (err) { console.error('MQTT message handler error', err); }
});
// ------

// ---Websocket (Socket.io) set up---
// Set up socket.io
io.on ('connection', (socket) => { // Detect a 'connection' event from a web browser
   console.log ('Connected to web client: ' + socket.id); // Log connection, return web client ID
   socket.on ('command', ({robotID, command}) => { // Detect a 'command' event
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

// Simple API: get recent logs
app.get('/api/logs/:robotId', async (req, res) => {
  const robotId = req.params.robotId;
  const docs = await logsCollection.find({ robotId }).sort({ ts: -1 }).limit(200).toArray();
  res.json(docs);
});
// ------

// Get web app UI
app.get('/', async (req, res) => {
   res.send(await readFile('./interfaces/index.html', 'utf8'));
});

const port = "3000"; // Server port
mongoose.connection.once('open', () => { // Detect 'open' event from MongoDB once
   console.log('Successfully connected to MongoDB');
   http.listen(port, () => console.log(`Server is running at http://localhost:${port}`)); // Server only listen to requests once the 'open' event has been emitted
})