// Import the functions you need from the SDKs you need
import { initializeApp } from "https://www.gstatic.com/firebasejs/10.8.0/firebase-app.js";
import { getDatabase, ref, get, onValue } from "https://www.gstatic.com/firebasejs/10.8.0/firebase-database.js";

// Your web app's Firebase configuration
// Replace these placeholders with your actual Firebase project credentials
const firebaseConfig = {
  apiKey: "AIzaSyD8wZC210knxLHwKT16h5i4nr3XU8Dsj-s",
  authDomain: "attendance-ec535.firebaseapp.com",
  databaseURL: "https://attendance-ec535-default-rtdb.firebaseio.com",
  projectId: "attendance-ec535",
  storageBucket: "attendance-ec535.firebasestorage.app",
  messagingSenderId: "139744382763",
  appId: "1:139744382763:web:e2ace7b844ff16612bff6e",
  measurementId: "G-TJZYLCYDS3"
};

// Initialize Firebase
const app = initializeApp(firebaseConfig);
const database = getDatabase(app);

export { database, ref, get, onValue };