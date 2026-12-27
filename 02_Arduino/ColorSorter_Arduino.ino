/*
 * Smart Conveyor Belt Color Sorting System
 * Introduction to Mechatronics (M1392)
 *
 * DC-motor conveyor with an FC-51 IR presence sensor and a TCS3200 color sensor.
 * A state machine drives the belt a fixed encoder distance after a box is
 * detected, then actuates two servos that sort the box into the red or green bin.
 *
 * Motor control: L298N with encoder feedback and a PD speed loop.
 * Color sensing: TCS3200 clear channel, pulseIn timing, fixed RGB windows.
 *
 * Source: appendix A.1 of the project report.
 */

#include <util/atomic.h>
// ================= COLOR SENSOR =================
#define S0 4
#define S1 5
#define S2 8
#define S3 12
#define OUT 13
int R, G;
// ================= LED =================
#define LedRed A2
#define LedGreen A0
// ================= MOTOR =================
#define ENCA 2
#define ENCB 3
#define PWM 6
#define IN1 7
#define IN2 11
volatile long posi = 0;
float prevPos = 0;
float velocity = 0;
float targetSpeed = 0;
float maxSpeed = 120;
float acceleration = 0.5;
float decelDistance = 400;
float eprev = 0;
float eintegral = 0;
long prevT = 0;
// ================= IR SENSOR =================
#define IR_PIN A1
// ================= ENCODER TARGET =================
#define TARGET_PULSES 1470
// ================= SERVO =================
const int servo1Pin = 9;
const int servo2Pin = 10;
// ================= SYSTEM STATE =================
enum State { WAIT_IR, RUN, STOP_GREEN, STOP_RED, SERVO1, SERVO2 };
State state = WAIT_IR;
String detectedColor = "NONE";
// ================= SETUP =================
void setup() {
Serial.begin(9600);
pinMode(S0, OUTPUT); pinMode(S1, OUTPUT);
pinMode(S2, OUTPUT); pinMode(S3, OUTPUT);
pinMode(OUT, INPUT);
digitalWrite(S0, HIGH); digitalWrite(S1, LOW);
pinMode(LedRed, OUTPUT); pinMode(LedGreen, OUTPUT);
digitalWrite(LedRed, LOW); digitalWrite(LedGreen, LOW);
pinMode(ENCA, INPUT); pinMode(ENCB, INPUT);
pinMode(PWM, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
attachInterrupt(digitalPinToInterrupt(ENCA), readEncoder, RISING);
pinMode(IR_PIN, INPUT);
pinMode(servo1Pin, OUTPUT); pinMode(servo2Pin, OUTPUT);
resetServos();
setMotor(0, 0);
}
// ================= LOOP =================
void loop() {
handleState();
Serial.print("R: "); Serial.print(R);
Serial.print(" G: "); Serial.print(G);
Serial.print(" Color : "); Serial.print(detectedColor);
Serial.print(" State : "); Serial.print(state);
Serial.print(" Pos: ");
long p;
ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { p = posi; }
Serial.print(p);
Serial.print(" Vel: "); Serial.println(velocity);
}
// ================= STATE MACHINE =================
void handleState() {
if(state == WAIT_IR) {
setMotor(0, 0);
if(digitalRead(IR_PIN) == LOW) {
delay(80);
if(digitalRead(IR_PIN) == LOW) {
int attempts = 0;
while(attempts < 5) {
readColor();
if(detectedColor != "NONE") { delay(3000); break; }
delay(2000);
attempts++;
}
if(detectedColor == "NONE") return;
ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { posi = 0; }
prevPos = 0; eprev = 0; eintegral = 0;
prevT = micros();
state = RUN;
}
}
}
else if(state == RUN) {
long currPos;
ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { currPos = posi; }
if(currPos >= TARGET_PULSES) {
targetSpeed = 0;
setMotor(0, 0);
delay(150);
if(detectedColor == "RED") state = STOP_RED;
else if(detectedColor == " GREEN ") state = STOP_GREEN;
else state = WAIT_IR;
} else {
long remaining = TARGET_PULSES - currPos;
if(currPos < 300 && targetSpeed < maxSpeed) {
targetSpeed += acceleration;
if(targetSpeed > maxSpeed) targetSpeed = maxSpeed;
}
if(remaining < decelDistance) {
float ratio = (float) remaining / decelDistance;
targetSpeed = max(20.0, maxSpeed * ratio);
}
updatePID();
}
}
else if(state == STOP_RED) { state = SERVO2; }
else if(state == STOP_GREEN) { state = SERVO1; }
else if(state == SERVO1) {
servoZero(servo1Pin); delay(1000);
servoPlus75(servo2Pin); delay(1000);
servoPlus75(servo1Pin); delay(1000);
resetServos();
digitalWrite(LedRed, LOW); digitalWrite(LedGreen, LOW);
detectedColor = "NONE";
state = WAIT_IR;
}
else if(state == SERVO2) {
servoZero(servo1Pin); delay(1000);
servoMinus90(servo2Pin); delay(1000);
servoPlus75(servo1Pin); delay(1000);
resetServos();
digitalWrite(LedRed, LOW); digitalWrite(LedGreen, LOW);
detectedColor = "NONE";
state = WAIT_IR;
}
}
// ================= COLOR DETECTION =================
void readColor() {
digitalWrite(LedRed, LOW); digitalWrite(LedGreen, LOW);
digitalWrite(S2, LOW); digitalWrite(S3, LOW);
R = pulseIn(OUT, LOW, 20000); delay(20);
digitalWrite(S2, HIGH); digitalWrite(S3, HIGH);
G = pulseIn(OUT, LOW, 20000); delay(20);
if(R > 40 && R < 300 && G > 120 && G < 550) {
digitalWrite(LedRed, HIGH);
detectedColor = "RED";
} else if(R > 130 && R < 360 && G > 90 && G < 250) {
digitalWrite(LedGreen, HIGH);
detectedColor = " GREEN ";
} else {
detectedColor = "NONE";
}
}
// ================= PID MOTOR =================
void updatePID() {
long currT = micros();
float deltaT = ((float)(currT - prevT)) / 1.0e6;
if(deltaT <= 0) return;
prevT = currT;
float currPos;
ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { currPos = posi; }
velocity = (currPos - prevPos) / deltaT;
prevPos = currPos;
float e = targetSpeed - abs(velocity);
float kp = 1.2;
float kd = 0.02;
float ki = 0;
float dedt = (e - eprev) / deltaT;
eintegral = eintegral + e * deltaT;
float u = kp * e + kd * dedt + ki * eintegral;
int pwr = constrain(abs(u), 0, 255);
setMotor(1, pwr);
eprev = e;
}
// ================= MOTOR =================
void setMotor(int dir, int pwmVal) {
analogWrite(PWM, pwmVal);
if(dir == 1) { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); }
else { digitalWrite(IN1, LOW); digitalWrite(IN2, LOW); }
}
// ================= ENCODER =================
void readEncoder() {
int b = digitalRead(ENCB);
if(b > 0) posi++;
else posi--;
}
// ================= SERVO =================
void servoWrite(int pin, int pulseWidth) {
for(int i = 0; i < 40; i++) {
digitalWrite(pin, HIGH);
delayMicroseconds(pulseWidth);
digitalWrite(pin, LOW);
delayMicroseconds(20000 - pulseWidth);
}
}
void servoMinus90(int pin) { servoWrite(pin, 500); }
void servoZero(int pin) { servoWrite(pin, 1500); }
void servoPlus75(int pin) { servoWrite(pin, 2500); }
void resetServos() {
servoPlus75(servo1Pin);
servoZero(servo2Pin);
delay(500);
}

