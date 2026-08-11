const express = require("express");
const http = require("http");
const socketIO = require("socket.io");
const bodyParser = require("body-parser");
const path = require("path");
const axios = require("axios");
const app = express();
const server = http.createServer(app);

const io = socketIO(server, {
    cors: {
        origin: "*"
    }
});


// Configuration
const PORT = 3000;

// ESP32 IP Address
const ESP32_IP = "192.168.1.90";

// Middleware
app.use(bodyParser.json());

app.use(express.static(path.join(__dirname, "public")));


// Store latest posture data
let latestData =
{
    status: "Waiting",

    current:
    {
        upperPitch:0,
        upperRoll:0,

        middlePitch:0,
        middleRoll:0,

        lowerPitch:0,
        lowerRoll:0
    },

    previous:
    {
        upperPitch:0,
        upperRoll:0,

        middlePitch:0,
        middleRoll:0,

        lowerPitch:0,
        lowerRoll:0
    },

    reference:
    {
        upperPitch:0,
        upperRoll:0,

        middlePitch:0,
        middleRoll:0,

        lowerPitch:0,
        lowerRoll:0
    },

    difference:{
        upperPitch:0,
        upperRoll:0,

        middlePitch:0,
        middleRoll:0,

        lowerPitch:0,
        lowerRoll:0
    }
};


// Receive ESP32 JSON
app.post("/posture",(req,res)=>
    {
    latestData=req.body;

    io.emit("postureData",latestData);

    console.clear();

    console.log("==============================");
    console.log("POSTURE UPDATE");
    console.log("==============================");

    console.log("Status :",latestData.status);

    console.log();

    console.log("Upper");

    console.log(
        latestData.current.upperPitch,
        latestData.current.upperRoll
    );

    console.log();

    console.log("Middle");

    console.log(
        latestData.current.middlePitch,
        latestData.current.middleRoll
    );

    console.log();

    console.log("Lower");

    console.log(
        latestData.current.lowerPitch,
        latestData.current.lowerRoll
    );

    res.sendStatus(200);
});


// Calibrate ESP32

app.post("/calibrate", async (req, res) =>{

    try{
        await axios.post(`http://${ESP32_IP}/calibrate`);

        console.log("==========================");
        console.log("Calibration Requested");
        console.log("==========================");

        res.send("Calibration Successful");
    }
    catch(err){
        console.log(err.message);

        res.status(500).send("ESP32 Not Reachable");
    }
});

// Socket.IO
io.on("connection", (socket) =>{

    console.log("Client Connected");

    // Send latest data immediately
    socket.emit("postureData", latestData);

    socket.on("disconnect", () =>
    {
        console.log("Client Disconnected");
    });
});


// API - Get Latest Data
app.get("/api/posture", (req, res) =>{
    res.json(latestData);
});


// Home Page
app.get("/", (req, res) =>{
    res.sendFile(path.join(__dirname, "public", "index.html"));
});


// Start Server
server.listen(PORT, () =>{
    console.log("=================================");
    console.log(" Posture Monitoring Server");
    console.log("=================================");
    console.log(`Server Running : http://localhost:${PORT}`);
    console.log("Waiting for ESP32...");
    console.log("=================================");
});