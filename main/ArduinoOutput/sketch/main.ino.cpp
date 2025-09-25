#include <Arduino.h>
#line 1 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\main.ino"
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>
#include <utility/imumaths.h>
// #include "Adafruit_VL53L1X.h"
#include <Adafruit_BME280.h>
#include <Servo.h>
#include <PID_v1.h>

#define SERVOMIN  210 // This is the 'minimum' pulse length count (out of 4096) original 100
#define SERVOMAX   300 // This is the 'maximum' pulse length count (out of 4096)  original 650
#define SERVO_FREQ 50 // Analog servos run at ~50 Hz updates
// #define IRQ_PIN 2
// #define XSHUT_PIN 3 ToF stuff

Servo ESC;     // create servo object to control the ESC

// Adafruit_VL53L1X vl53 = Adafruit_VL53L1X(XSHUT_PIN, IRQ_PIN);

Adafruit_BNO055 bno = Adafruit_BNO055(55, 0x29, &Wire);
Adafruit_BME280 bme;

int pulse_width;  // value from the analog pin
bool newValsRecv = false;
bool setupDone = false;

// our servo # counter and offsets
uint8_t servonum = 0;
Servo myservo0;
Servo myservo1;
Servo myservo2;
Servo myservo3; //create servo object

int offsets[4]; // Declare an array for servo values

int pos0 = 0;
int pos1 = 0;
int pos2 = 0;
int pos3 = 0;

double Kp = 3;
double Kd = 0;
double Ki = 1;

const float alpha = 0.05;

int  killswitch = 9; 

// Yaw control variables
double SetpointYaw, InputYaw, OutputYaw;
double KpYaw=Kp, KiYaw=Ki, KdYaw=Kd; //add another Kd_a for altitude
PID PID_Yaw(&InputYaw, &OutputYaw, &SetpointYaw, KpYaw, KiYaw, KdYaw, DIRECT);

// Pitch control variables
double SetpointPitch, InputPitch, OutputPitch;
double KpPitch=Kp, KiPitch=Ki, KdPitch=Kd; //equal to above 
PID PID_Pitch(&InputPitch, &OutputPitch, &SetpointPitch, KpPitch, KiPitch, KdPitch, DIRECT);

double yaw_reading, pitch_reading;

#line 61 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\main.ino"
void setup();
#line 122 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\main.ino"
void calibrate_and_start_esc();
#line 131 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\main.ino"
void setVaneAngle(uint8_t servo_num, double percent);
#line 150 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\main.ino"
void adjustYaw(double percent);
#line 155 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\main.ino"
void adjustPitch(double percent);
#line 160 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\main.ino"
void YawPitchTest();
#line 180 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\main.ino"
void servosTest(int servo);
#line 194 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\main.ino"
void loop();
#line 309 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\main.ino"
double readAltitude();
#line 314 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\main.ino"
void readOrientation(double &yaw, double &pitch);
#line 61 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\main.ino"
void setup() {
  Serial.begin(115200);

  while (!Serial) delay(10);  
  // Serial.println("ROCKET");

  //attach all servos (4)
  myservo0.attach(2);
  myservo1.attach(3);
  myservo2.attach(4);
  myservo3.attach(5);


  // Attaching the ESC and LED pins
  ESC.attach(7,1000,2000); // (pin, min pulse width, max pulse width in microseconds)

  // pinMode(LED_BUILTIN, OUTPUT);
  pinMode(killswitch,INPUT);

  // Setting up sensors
  Wire.begin();

  // IMU
  if (!bno.begin())
  {
    // Serial.print("Ooops, no BNO055 detected ... Check your wiring or I2C ADDR!");
    while (1);
  }
  bno.setExtCrystalUse(true);

  // remapping IMU to work upside down 
  // bno.setAxisRemap(Adafruit_BNO055::REMAP_CONFIG_P5);  
  // bno.setAxisSign(Adafruit_BNO055::REMAP_SIGN_P5);

  // Altimeter
  // if (!bme.begin(0x76)) 
  // {
  //   Serial.println("Could not find a valid BME280 sensor, check wiring!");
  //   while (1);
  // }

  delay(1000);

  // Servo angle offsets
  offsets[0] = -10;
  offsets[1] = 0;
  offsets[2] = -5;
  offsets[3] = 0;

  // Initialize the PID objects
  PID_Yaw.SetMode(AUTOMATIC);
  PID_Yaw.SetSampleTime(10); // Adjust based on your system's needs
  PID_Yaw.SetOutputLimits(0, 100); // Adjust based on your yaw control system

  PID_Pitch.SetMode(AUTOMATIC);
  PID_Pitch.SetSampleTime(10); // Adjust based on your system's needs
  PID_Pitch.SetOutputLimits(0, 100); // Example limits for pitch angle adjustments

  delay(10);
}

void calibrate_and_start_esc() {
  // Serial.println("ESC Setting up...");
  ESC.write(180); //setting to full throttle/max pulse_width
  delay(5000); //should beep two times 

  ESC.write(0); //setting to zero throttle
  delay(5000); //should beep five times
}

void setVaneAngle(uint8_t servo_num, double percent) {
    // where 0 is fully left, 100 is fully right 
    int offset = offsets[servo_num];
    int angle =  45 + 0.45 * percent; // normalizing the range of servo between 210-300

    if (servo_num == 0){
      myservo0.write(angle+offset);
    }
    else if (servo_num == 1){
      myservo1.write(angle+offset);
    }
    else if (servo_num == 2){
      myservo2.write(angle+offset);
    }
    else if (servo_num == 3){
      myservo3.write(angle+offset);
    }
}

void adjustYaw(double percent) {
  setVaneAngle(0, percent);
  setVaneAngle(2, 100-percent);
}

void adjustPitch(double percent) {
  setVaneAngle(1, percent);
  setVaneAngle(3, 100-percent);
}

void YawPitchTest() {
    adjustYaw(0);
    delay(500);
    adjustYaw(50);
    delay(500);
    adjustYaw(100);
    delay(500);
    adjustYaw(50);
    delay(500);

    adjustPitch(0);
    delay(500);
    adjustPitch(50);
    delay(500);
    adjustPitch(100);
    delay(500);
    adjustPitch(50);
    delay(500);
}

void servosTest(int servo) {
  setVaneAngle(servo,0);
  delay(500);

  setVaneAngle(servo,50);
  delay(500);

  setVaneAngle(servo,100);
  delay(500);

  setVaneAngle(servo,50);
  delay(500);
}

void loop() {
  // Test Code Snippet
  // while (1) {
  //   YawPitchTest();
  //   servosTest(0);
  //   readOrientation(InputYaw, InputPitch);
  //   delay(300);
  // }


  // Setting up ESC/DC Motor //
  while (setupDone == false) {
    calibrate_and_start_esc();
    adjustYaw(50);
    adjustPitch(50);

    setupDone = true;
  }

  // Defining setpoints //
  imu::Vector<3> euler = bno.getVector(Adafruit_BNO055::VECTOR_EULER);
  double yaw = euler.z();    // Heading
  double pitch = euler.y();  // Pitch

  SetpointYaw = 0;
  SetpointPitch = 0;
  int setThrust = 70;
  // int SetpointAltitude = 0; 

  static float p, i, d;

  // Reading in PID values if available //
  if (Serial.available()) {
  // Read the data until newline
    // Serial.println("PID Vals Recv.");

    String data = Serial.readStringUntil("xx");

    // Extract P, I, D values from the data string
    int indexP = data.indexOf("P:") + 2; // Start of P value
    int indexI = data.indexOf("I:") + 2; // Start of I label
    int indexD = data.indexOf("D:") + 2; // Start of D label
    int indexEnd = data.indexOf("xx");

    // Should add indexing failure handling (?)

    // Adjusted extraction of substrings for P, I, D values
    String pStr = data.substring(indexP, indexI - 2); // Extract P value, assuming there's a space or comma before I
    String iStr = data.substring(indexI, indexD - 2); // Extract I value
    String dStr = data.substring(indexD, indexEnd); // Extract D value, until the end of the string

    // Debug: Print extracted strings to verify correct extraction
    // Serial.print("\nRECV:");
    // Serial.println(pStr); // Should print only the P value correctly
    // Serial.println(iStr);
    // Serial.println(dStr);

    // Optionally convert string values to float if decimal values are needed
    p = pStr.toFloat();
    i = iStr.toFloat();
    d = dStr.toFloat();
    // Use P, I, D as needed
    
    newValsRecv = true;
  }

  // Setting new Kp, Ki, Kd if recieved //
  if (newValsRecv == true) {
    // Serial.print("\n New vals set: ");

    Serial.println(p); // Should print only the P value correctly
    Serial.println(i);
    Serial.println(d);

    PID_Yaw.SetTunings(p, i, d);
    PID_Pitch.SetTunings(p, i, d);
    
    newValsRecv = false;
  }

  // This is to set a new "starting" (target) yaw/pitch
  double tempInputYaw = 0;
  double tempInputPitch = 0;
  // readOrientation(tempInputYaw, tempInputPitch);

  // Main PID Loop //
  while(digitalRead(killswitch) == HIGH) {
    // Serial.println("....");
    ESC.write(setThrust);
    // InputAltitude = readAltitude(); // Implement this function to read from your barometer
    

    readOrientation(InputYaw, InputPitch); // This updates InputYaw and InputPitch

    InputYaw = InputYaw-tempInputYaw;
    InputPitch = InputPitch-tempInputPitch;

    // Compute PID outputs
    PID_Yaw.Compute();
    PID_Pitch.Compute();
    
    // Adjust thrust and servos based on PID outputs
    // adjustThrust(OutputThrust);
    adjustYaw(OutputYaw);
    adjustPitch(OutputPitch);

    delay(10);
  }

  ESC.write(0); //setting to zero throttle
  // Serial.println("Stopped...");
  delay(10);
}

// Functions to read sensors, adjust actuators, and define desired states
double readAltitude() {
  // Read and return altitude from barometer
  return 0.0; // Placeholder
}

void readOrientation(double &yaw, double &pitch) {
  imu::Vector<3> euler = bno.getVector(Adafruit_BNO055::VECTOR_EULER);

  yaw_reading = (euler.z()); 
  pitch_reading = (euler.y());  

  // Serial.println("Temp Yaw & Pitch: ");
  // Serial.println(yaw_reading);
  // Serial.println(pitch_reading);

  // Serial.println("Current Yaw & Pitch: ");
  // Serial.println(yaw);
  // Serial.println(pitch);


  // Serial.println("Yaw Differences: ");
  // Serial.println(fabs(yaw_reading-yaw));
  // Serial.println("Pitch Differences: ");
  // Serial.println(fabs(pitch_reading-pitch));

  // Serial.println("\n");


  // Handling bad IMU

  // Disregard exctly zero values
  // if (yaw_reading != 0) {
  //   // First, bin the readings
  //   float new_yaw_binned = floor(yaw_reading / 2.5) * 2.5; 
  //   float new_pitch_binned = floor(pitch_reading / 2.5) * 2.5; 

  //   // Then apply the low pass filter to the binned values
  //   float new_yaw_filtered = alpha * new_yaw_binned + (1-alpha) * yaw;
  //   float new_pitch_filtered = alpha * new_pitch_binned + (1-alpha) * pitch;

  //   // Check for large jumps (using the filtered values against the last stable reading)
  //   if (abs(new_yaw_filtered - yaw) <= 15) {
  //       yaw = new_yaw_filtered;
  //   }
  //   if (abs(new_pitch_filtered - pitch) <= 15) {
  //       pitch = new_pitch_filtered;
  //   }
  // }

  // Disregard exctly zero values
  if (yaw_reading != 0) {
    // First, bin the readings
    // float new_yaw_binned = floor(yaw_reading / 2.5) * 2.5; 
    // float new_pitch_binned = floor(pitch_reading / 2.5) * 2.5; 

    // Then apply the low pass filter to the binned values
    // float new_yaw_filtered = alpha * new_yaw_binned + (1-alpha) * yaw;
    // float new_pitch_filtered = alpha * new_pitch_binned + (1-alpha) * pitch;

    // Check for large jumps (using the filtered values against the last stable reading)
    if (abs(yaw_reading - yaw) <= 20) {
        yaw = yaw_reading;
    }

    if (abs(pitch_reading - pitch) <= 20) {
        pitch = pitch_reading;
    }
  }


  // && fabs(yaw_reading-yaw)<10 && fabs(pitch_reading-pitch)<10


  // Serial.println("Sensor Yaw & Pitch: ");
  // Serial.println(yaw);
  // Serial.println(pitch);

  // Serial.println("\n");


  // // For UART comm. with ESP8266
  Serial.print("Y:");
  Serial.print(yaw);
  Serial.print("P:");
  Serial.print(pitch);
  Serial.print("!");
}



 
#line 1 "C:\\Users\\razaa\\OneDrive\\Documents\\projects\\capstone\\main\\main\\wifi_server.ino"

// #include <ESP8266WiFi.h>
// #include <ArduinoJson.h>

// const char* ssid = "PAYLOAD";
// const char* password = "12345678";

// WiFiServer server(23);

// void setup() {
//   Serial.begin(115200);
//   pinMode(4, OUTPUT);
  
//   WiFi.softAP(ssid, password);
//   Serial.println("AP Started");
//   Serial.print("IP Address: ");
//   Serial.println(WiFi.softAPIP());

//   server.begin();
//   Serial.println("Server started");
// }

// void loop() {
//   //Making sure killswitch is OFF by default
//   digitalWrite(4, LOW);

//   // Check for a client connection
//   WiFiClient client = server.available();
//   if (!client) {
//     return; // If no client is connected, do nothing
//   }

//   Serial.println("Client connected.");
//   while (client.connected()) { // Loop as long as the client is connected
//     if (client.available()) {
//       StaticJsonDocument<256> doc;
//       DeserializationError error = deserializeJson(doc, client);

//       if (error) {
//         Serial.print("deserializeJson() failed: ");
//         Serial.println(error.c_str());
//         continue; // Skip to the next iteration of the loop
//       }

//       String type = doc["type"]; // Get the message type
//       // Serial.print("Received Type: ");
//       // Serial.println(type);

//       if (type == "kill_switch") {
//         int value = doc["value"]; // Get the kill switch value
//         digitalWrite(4, value == 1 ? LOW : HIGH); // Handle the kill switch
//         Serial.print("Kill Switch Value: ");
//         Serial.println(value);
//       } else if (type == "pid") {
//         float p = doc["p"]; // Get P value
//         float i = doc["i"]; // Get I value
//         float d = doc["d"]; // Get D value

//         // Transmit PID values over TX
//         Serial.print("P:");
//         Serial.print(p);
//         Serial.print("I:");
//         Serial.print(i);
//         Serial.print("D:");
//         Serial.print(d);
//         Serial.println("xx");


//         // String pidMessage = String(p) + ":" + String(i) + ":" + String(d) + "\n";
//         // Serial.print(pidMessage); // This line sends the PID string over TX
//       }

//       // Clear the buffer to ensure no stale data is processed
//       while(client.available()) client.read();
//     }
//   }
//   Serial.println("Client disconnected.");
// }
