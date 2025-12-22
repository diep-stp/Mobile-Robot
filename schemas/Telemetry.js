const mongoose = require('mongoose'); // Include mongoose dependency
const Schema = mongoose.Schema; // Include mongoose schema

const telemetrySchema = new Schema ({
   logtime: {
      type: Date,
      default: Date.now,
      required: true
   },
   topic: {
      type: String,
      required: true
   }
});

module.exports = mongoose.model('Telemetry', telemetrySchema);