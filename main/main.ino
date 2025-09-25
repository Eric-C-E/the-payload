
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <Servo.h>
#include <PID_v1.h>


// called this way, it uses the default address 0x40
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

#define SERVOMIN  210 // This is the 'minimum' pulse length count (out of 4096) original 100
#define SERVOMAX   300// This is the 'maximum' pulse length count (out of 4096)  original 650
#define USMIN  500 // This is the rounded 'minimum' microsecond length based on the minimum pulse of 150
#define USMAX  2500 // This is the rounded 'maximum' microsecond length based on the maximum pulse of 600
#define SERVO_FREQ 50 // Analog servos run at ~50 Hz updates

Servo ESC;     // create servo object to control the ESC
int pulse_width;  // value from the analog pin
bool setupDone = false;

// our servo # counter
uint8_t servonum = 0;

// Setting offsets
int offsets[4]; // Declare an array for servo values


// // Altitude control variables
// double SetpointAltitude, InputAltitude, OutputThrust;
// double KpAlt=2, KiAlt=5, KdAlt=1;
// PID PIDAltitude(&InputAltitude, &OutputThrust, &SetpointAltitude, KpAlt, KiAlt, KdAlt, DIRECT);

// // Orientation control variables
// double SetpointOrientation, InputOrientation, OutputServo;
// double KpOri=4, KiOri=0.2, KdOri=0.5;
// PID PIDOrientation(&InputOrientation, &OutputServo, &SetpointOrientation, KpOri, KiOri, KdOri, DIRECT);

void setup() {
  Serial.begin(9600);
  Serial.println("8 channel Servo test!");

  // Attach the ESC on pin 9
  ESC.attach(22,1000,2000); // (pin, min pulse width, max pulse width in microseconds)
  pinMode(LED_BUILTIN, OUTPUT);
  pwm.begin();

  pwm.setOscillatorFrequency(25000000);
  pwm.setPWMFreq(SERVO_FREQ);  // Analog servos run at ~50 Hz updates

  offsets[0] = -15;
  offsets[1] = 5;
  offsets[2] = 0;
  offsets[3] = 0;

  // Initialize the PID objects
  // PIDAltitude.SetMode(AUTOMATIC);
  // PIDAltitude.SetSampleTime(10); // Adjust based on your system's needs
  // PIDAltitude.SetOutputLimits(-255, 255); // Adjust based on your thrust control system

  // PIDOrientation.SetMode(AUTOMATIC);
  // PIDOrientation.SetSampleTime(10); // Adjust based on your system's needs
  // PIDOrientation.SetOutputLimits(-90, 90); // Example limits for servo angle adjustments

  delay(10);
}

// You can use this function if you'd like to set the pulse length in seconds
// e.g. setServoPulse(0, 0.001) is a ~1 millisecond pulse width. It's not precise!
void setServoPulse(uint8_t n, double pulse) {
  double pulselength;
  
  pulselength = 1000000;   // 1,000,000 us per second
  pulselength /= SERVO_FREQ;   // Analog servos run at ~60 Hz updates
  Serial.print(pulselength); Serial.println(" us per period"); 
  pulselength /= 4096;  // 12 bits of resolution
  Serial.print(pulselength); Serial.println(" us per bit"); 
  pulse *= 1000000;  // convert input seconds to us
  pulse /= pulselength;
  Serial.println(pulse);
  pwm.setPWM(n, 0, pulse);
}

void calibrate_and_start() {
  ESC.write(180); //setting to full throttle/max pulse_width
  delay(5000); //should beep two times 

  ESC.write(0); //setting to zero throttle
  delay(5000); //should beep five times
}

void setServoAngle(uint8_t n, double pulse) {
  //implement properly
    int offset = offsets[n];
    for (uint16_t pulselen = SERVOMIN; pulselen < SERVOMAX*pulse/100; pulselen++) {
          pwm.setPWM(servonum+n, 0, pulselen+offset);
    }
}

void loop() {
  if (setupDone == false) {
    calibrate_and_start();
    setupDone = true;
    digitalWrite(LED_BUILTIN,HIGH);
    delay(3000);
    digitalWrite(LED_BUILTIN,LOW);
  }

  // for (uint16_t pulselen = SERVOMIN; pulselen < SERVOMAX; pulselen++) {
  //   pwm.setPWM(servonum, 0, pulselen-15);
  //   pwm.setPWM(servonum+1, 0, pulselen+5);
  //   pwm.setPWM(servonum+2, 0, pulselen);
  //   pwm.setPWM(servonum+3, 0, pulselen);
  //   delay(10);
  // }

  // //delay(500);
  // for (uint16_t pulselen = SERVOMAX; pulselen > SERVOMIN; pulselen--) {
  //   pwm.setPWM(servonum, 0, pulselen-15);
  //   pwm.setPWM(servonum+1, 0, pulselen+5);
  //   pwm.setPWM(servonum+2, 0, pulselen);
  //   pwm.setPWM(servonum+3, 0, pulselen);
  //   delay(10);
  // }

  setServoAngle(0, 25);
  ESC.write(25);    // Send the signal to the ESC
  setServoAngle(0, 50);

  // while(1) {
  //     InputAltitude = readAltitude(); // Implement this function to read from your barometer
  //     InputOrientation = readOrientation(); // Implement this function to read from your IMU

  //     // Define your Setpoints (desired states)
  //     SetpointAltitude = 0; // Implement this based on your landing logic
  //     SetpointOrientation = 0; // Implement this based on your landing logic

  //     // Compute PID outputs
  //     PIDAltitude.Compute();
  //     PIDOrientation.Compute();
      
  //      // Adjust thrust and servos based on PID outputs
  //     adjustThrust(OutputThrust);
  //     adjustServos(OutputServo);

  //     delay(100);

  // }

}

// Functions to read sensors, adjust actuators, and define desired states
double readAltitude() {
  // Read and return altitude from barometer
  return 0.0; // Placeholder
}

double readOrientation() {
  // Read and return orientation from IMU
  return 0.0; // Placeholder
}

void adjustThrust(double thrust) {
  // Adjust rocket thrust based on PID output
  // Placeholder: Implement your thrust control logic here
}

void adjustServos(double servoAngle) {
  // Adjust servo angles based on PID output
  // Placeholder: Implement your servo control logic here
}

