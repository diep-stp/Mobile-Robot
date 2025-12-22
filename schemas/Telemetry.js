const mongoose = require('mongoose'); // Include mongoose dependency
const Schema = mongoose.Schema; // Include mongoose schema

const telemetrySchema = new Schema ({
   robotID: {
      type: String,
      required: true
   },
   logtime: {
      type: Date,
      default: Date.now,
   },
   topic: {
      type: String,
      required: true
   },
   payload: {
      type: Schema.Types.Mixed,
      required: true
   }
});

module.exports = mongoose.model('Telemetry', telemetrySchema);