/*
 * XMotion Sumo Robot - IR-Only Search Priority Test
 * Spins until front JS40 IR locks on, with flanks nudging spin direction only.
 */

 #include <Arduino.h>

 // === JS40 IR SENSOR PINS ===
 const uint8_t IR_FRONT  = 12;
 const uint8_t IR_LEFT   = 1;
 const uint8_t IR_RIGHT  = 4;
 
 // === MOTOR PINS ===
 const uint8_t MOTOR_LEFT_PWM  = 9;
 const uint8_t MOTOR_LEFT_DIR  = 5;
 const uint8_t MOTOR_RIGHT_PWM = 10;
 const uint8_t MOTOR_RIGHT_DIR = 13;
 
 // === BEHAVIOUR CONSTANTS ===
 const int ATTACK_SPEED       = 255;
 const int SPIN_SPEED         = 150;
 const int NUDGE_SPEED        = 140;
 const unsigned long NUDGE_TIME_MS = 120;
 const unsigned long START_DELAY_MS = 5000;
 const uint8_t IR_SAMPLES = 40;
 
 struct IrSensor {
   uint8_t pin;
   uint8_t idleState;     // level seen most often during calibration
   uint8_t activeState;   // level considered "opponent present"
 };
 
 enum IrIndex {
   IR_IDX_FRONT = 0,
   IR_IDX_LEFT,
   IR_IDX_RIGHT,
   IR_COUNT
 };
 
 IrSensor irSensors[IR_COUNT] = {
   {IR_FRONT, HIGH, LOW},
   {IR_LEFT, HIGH, LOW},
   {IR_RIGHT, HIGH, LOW}
 };
 
 int spinDirection = 1;            // 1 = clockwise, -1 = counter clockwise
 unsigned long nudgeUntil = 0;
 int nudgeDirection = 0;           // -1 turn left, +1 turn right, 0 none
volatile bool didBurst = false;
 
 void calibrateIRSensors();
 bool irActive(IrIndex idx);
 void drive(int leftSpeed, int rightSpeed);
 void stopMotors();
 
 void setup() {
   for (uint8_t i = 0; i < IR_COUNT; ++i) {
     pinMode(irSensors[i].pin, INPUT_PULLUP);
   }
 
   pinMode(MOTOR_LEFT_PWM, OUTPUT);
   pinMode(MOTOR_LEFT_DIR, OUTPUT);
   pinMode(MOTOR_RIGHT_PWM, OUTPUT);
   pinMode(MOTOR_RIGHT_DIR, OUTPUT);
 
   stopMotors();
   delay(START_DELAY_MS);
   calibrateIRSensors();
 }
 
 void loop() {
  if (!didBurst) {
    unsigned long t0 = millis();
    while (millis() - t0 < 500) {
      // Burst to front-left (approx 45 degrees) at high speed
      drive(200, 255);
      delay(1);
    }
    stopMotors();
    didBurst = true;
  }
  
   const unsigned long now = millis();
   const bool frontSeen = irActive(IR_IDX_FRONT);
   const bool leftSeen  = irActive(IR_IDX_LEFT);
   const bool rightSeen = irActive(IR_IDX_RIGHT);
 
   if (frontSeen) {
     nudgeDirection = 0;
     nudgeUntil = 0;
     drive(ATTACK_SPEED, ATTACK_SPEED);
     return;
   }
 
   if (leftSeen && !rightSeen) {
     spinDirection = -1;
     nudgeDirection = -1;
     nudgeUntil = now + NUDGE_TIME_MS;
   } else if (rightSeen && !leftSeen) {
     spinDirection = 1;
     nudgeDirection = 1;
     nudgeUntil = now + NUDGE_TIME_MS;
   }
 
   if (nudgeDirection != 0 && now < nudgeUntil) {
     const int turn = (nudgeDirection > 0) ? NUDGE_SPEED : -NUDGE_SPEED;
     drive(turn, -turn);
     return;
   }
 
   nudgeDirection = 0;
   drive(spinDirection * SPIN_SPEED,
         -spinDirection * SPIN_SPEED);
 }
 
 void calibrateIRSensors() {
   for (uint8_t i = 0; i < IR_COUNT; ++i) {
     uint16_t highCount = 0;
     uint16_t lowCount = 0;
 
     for (uint8_t s = 0; s < IR_SAMPLES; ++s) {
       const int reading = digitalRead(irSensors[i].pin);
       if (reading == HIGH) {
         ++highCount;
       } else {
         ++lowCount;
       }
       delay(4);
     }
 
     if (highCount == lowCount) {
       irSensors[i].idleState = HIGH;
       irSensors[i].activeState = LOW;
     } else {
       irSensors[i].idleState = (highCount > lowCount) ? HIGH : LOW;
       irSensors[i].activeState = (irSensors[i].idleState == HIGH) ? LOW : HIGH;
     }
   }
 }
 
 bool irActive(IrIndex idx) {
   const uint8_t raw = digitalRead(irSensors[idx].pin);
   return raw == irSensors[idx].activeState;
 }
 
 void drive(int leftSpeed, int rightSpeed) {
   leftSpeed = constrain(leftSpeed, -255, 255);
   rightSpeed = constrain(rightSpeed, -255, 255);
 
   if (leftSpeed >= 0) {
     digitalWrite(MOTOR_LEFT_DIR, HIGH);
     analogWrite(MOTOR_LEFT_PWM, leftSpeed);
   } else {
     digitalWrite(MOTOR_LEFT_DIR, LOW);
     analogWrite(MOTOR_LEFT_PWM, -leftSpeed);
   }
 
   if (rightSpeed >= 0) {
     digitalWrite(MOTOR_RIGHT_DIR, HIGH);
     analogWrite(MOTOR_RIGHT_PWM, rightSpeed);
   } else {
     digitalWrite(MOTOR_RIGHT_DIR, LOW);
     analogWrite(MOTOR_RIGHT_PWM, -rightSpeed);
   }
 }
 
 void stopMotors() {
   analogWrite(MOTOR_LEFT_PWM, 0);
   analogWrite(MOTOR_RIGHT_PWM, 0);
 }
 
