const mongoose = require ('mongoose'); // Include mongoose dependency

// ---Asynchronous function to connect to MongoDB---
// Syntax 1
async function connectToDatabase () { 
   try {
      await mongoose.connect(process.env.DATABASE_URI);
   } catch (err) {
      console.error('Failed to connect to MongoDB, error: ', err);
   }
}

// Syntax 2
// const connectToDatabase = async () => {
//    try {
//       await mongoose.connect(process.env.DATABASE_URI);
//    } catch (err) {
//       console.error('Failed to connect to MongoDB, error: ', err);
//    }
// }

module.exports = connectToDatabase // Export function
// ------