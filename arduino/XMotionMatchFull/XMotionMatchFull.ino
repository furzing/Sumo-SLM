/*
  XMotion Mega V2 + DFRobot BN0055/BNO055 rules-only sumo controller.
  Arduino IDE board: Arduino Leonardo. No external library is required.

  Lines: A4=front-middle, A2=rear-left, A1=rear-right
  IR: D0=hard-left, D4=hard-right, D1=front-left, D14=front-middle,
      D12=front-right
  Motors: left D9 PWM/D5 DIR, right D10 PWM/D13 DIR
  Start/MicroStart: D11 active HIGH, followed by a five-second delay
  BNO055: XMotion I2C expansion SDA/SCL; VCC=5V, GND=GND
*/

#include <Arduino.h>
#include <Wire.h>
#include <EEPROM.h>

constexpr uint8_t LINE_FC=A4, LINE_RL=A2, LINE_RR=A1;
constexpr uint8_t IR_FL=1, IR_FC=14, IR_FR=12, IR_L=0, IR_R=4, START_PIN=11;
constexpr uint8_t LEFT_PWM=9, LEFT_DIR=5, RIGHT_PWM=10, RIGHT_DIR=13;
constexpr uint8_t START_ACTIVE_LEVEL=HIGH;
constexpr uint8_t IR_DETECTED_LEVEL=HIGH;
// Verified on the assembled robot: the installed motor wiring is reversed
// relative to the controller's positive-command convention.
constexpr bool LEFT_INVERTED=true, RIGHT_INVERTED=true;

constexpr uint32_t START_DELAY_MS=5000;
constexpr uint32_t EDGE_CLEAR_HOLD_MS=65, EDGE_RECOVERY_MS=100;
constexpr uint32_t PUSH_TURN_MS=180, PUSH_DASH_MS=220, PUSH_COOLDOWN_MS=450;
constexpr uint32_t STALEMATE_MS=900, IMU_STALE_MS=60, BNO_RETRY_MS=1000;
constexpr int ATTACK=255, TRACK_FAST=210, TRACK_CENTER=165, TRACK_SLOW=78, SEARCH=145;
constexpr int EDGE_MIXED_TURN=180, PUSH_TURN_FAST=240, PUSH_TURN_REVERSE=80, PUSH_DASH=220;
constexpr int MIN_CAL_SPAN=40;
constexpr float AXIAL_IMPACT_MS2=1.6f, SIDE_PUSH_MS2=1.2f, UNEXPECTED_YAW_DPS=120.0f;
constexpr uint8_t PUSH_SCORE_TRIGGER=6, PUSH_SCORE_MAX=10;

enum EdgeBits:uint8_t { EDGE_NONE=0, EDGE_FC=1, EDGE_RL=2, EDGE_RR=4 };
enum Opponent:uint8_t { OPP_NONE, OPP_FRONT, OPP_FRONT_LEFT, OPP_FRONT_RIGHT, OPP_LEFT, OPP_RIGHT, OPP_AMBIGUOUS };
enum Action:uint8_t { ACT_STOP, ACT_SEARCH_LEFT, ACT_SEARCH_RIGHT, ACT_TRACK_LEFT, ACT_TRACK_RIGHT,
  ACT_ATTACK, ACT_CURVE_LEFT, ACT_CURVE_RIGHT, ACT_PUSH_TURN_LEFT, ACT_PUSH_TURN_RIGHT,
  ACT_PUSH_DASH, ACT_EDGE_ESCAPE, ACT_EDGE_RECOVER };
enum PushCause:uint8_t { PUSH_NONE, PUSH_FRONT_IMPACT, PUSH_FROM_LEFT, PUSH_FROM_RIGHT, PUSH_UNEXPECTED_YAW, PUSH_STALEMATE };

struct Command { int left, right; Action action; };
struct Calibration { uint16_t black[3]; uint16_t white[3]; uint16_t magic; uint8_t captured; uint8_t version; };
struct Imu {
  float ax, ay, gz;
  bool ready, healthy, hasSample, newSample;
  uint8_t address, failures;
  uint32_t lastGoodAt;
};
struct IrFilter { uint8_t score; bool state; };

constexpr uint16_t CAL_MAGIC=0x585A;
constexpr uint8_t CAL_VERSION=6, CAL_BLACK=1, CAL_WHITE_FC=2, CAL_WHITE_RL=4, CAL_WHITE_RR=8;
constexpr uint8_t CAL_ALL=CAL_BLACK|CAL_WHITE_FC|CAL_WHITE_RL|CAL_WHITE_RR;
Calibration cal{};
Imu imu{};
IrFilter irFilters[5]{};
bool whiteState[3]{};
bool requested=false, armPending=false, running=false, searchLeft=true, logging=false;
bool startPrevious=false, localStartLatched=false;
bool edgeActive=false, edgeRecovering=false, pushTurnLeft=true;
uint32_t startReadyAt=0, edgeLastSeenAt=0, edgeRecoveryUntil=0;
uint32_t pushTurnUntil=0, pushDashUntil=0, pushCooldownUntil=0;
uint32_t frontContactSince=0, lastLog=0, lastImu=0, lastIrSample=0, lastBnoRetry=0;
uint8_t edgeLast=EDGE_NONE, frontPushScore=0, leftPushScore=0, rightPushScore=0, yawPushScore=0;
PushCause lastPushCause=PUSH_NONE;
Command lastApplied{0,0,ACT_STOP}, edgeLastCommand{0,0,ACT_STOP}, edgeRecoveryCommand{0,0,ACT_STOP};

// --------------------------- Motor output ---------------------------------
void motor(uint8_t pwm,uint8_t dir,int value,bool inverted) {
  value=constrain(value,-255,255);
  if(inverted) value=-value;
  digitalWrite(dir,value>=0?HIGH:LOW);
  analogWrite(pwm,abs(value));
}
void drive(const Command& c) {
  motor(LEFT_PWM,LEFT_DIR,c.left,LEFT_INVERTED);
  motor(RIGHT_PWM,RIGHT_DIR,c.right,RIGHT_INVERTED);
  lastApplied=c;
}
void stopMotors() {
  analogWrite(LEFT_PWM,0);
  analogWrite(RIGHT_PWM,0);
  lastApplied={0,0,ACT_STOP};
}
Command turnLeftCommand(int speed,Action action) { return Command{-speed,speed,action}; }
Command turnRightCommand(int speed,Action action) { return Command{speed,-speed,action}; }

// --------------------------- BNO055 I2C -----------------------------------
constexpr uint8_t BNO_CHIP_ID=0x00, BNO_GYRO_Z_LSB=0x18;
constexpr uint8_t BNO_LINEAR_ACCEL_X_LSB=0x28, BNO_OPR_MODE=0x3D, BNO_PWR_MODE=0x3E;
constexpr uint8_t BNO_CONFIG=0x00, BNO_IMUPLUS=0x08, BNO_NORMAL_POWER=0x00;
bool bnoRead(uint8_t reg,uint8_t* out,uint8_t count) {
  Wire.beginTransmission(imu.address); Wire.write(reg);
  if(Wire.endTransmission(false)!=0) return false;
  if(Wire.requestFrom((int)imu.address,(int)count)!=(int)count) return false;
  for(uint8_t i=0;i<count;i++) out[i]=Wire.read();
  return true;
}
bool bnoWrite(uint8_t reg,uint8_t value) {
  Wire.beginTransmission(imu.address); Wire.write(reg); Wire.write(value);
  return Wire.endTransmission()==0;
}
int16_t i16(const uint8_t* b) { return (int16_t)(b[0]|((uint16_t)b[1]<<8)); }
bool bnoBegin() {
  imu.ready=false; imu.healthy=false; imu.hasSample=false; imu.newSample=false; imu.failures=0;
  Wire.begin(); Wire.setClock(400000);
  const uint8_t addresses[2]={0x28,0x29};
  bool found=false;
  for(uint8_t index=0;index<2;index++) {
    uint8_t id=0; imu.address=addresses[index];
    if(bnoRead(BNO_CHIP_ID,&id,1)&&id==0xA0) { found=true; break; }
  }
  if(!found) return false;
  if(!bnoWrite(BNO_OPR_MODE,BNO_CONFIG)) return false;
  delay(25);
  if(!bnoWrite(BNO_PWR_MODE,BNO_NORMAL_POWER)) return false;
  delay(10);
  if(!bnoWrite(BNO_OPR_MODE,BNO_IMUPLUS)) return false;
  delay(25);
  imu.ready=true;
  return true;
}
void imuFailure() {
  if(imu.failures<255) imu.failures++;
  if(imu.failures>=3) {
    imu.healthy=false; imu.newSample=false;
    imu.ax=0; imu.ay=0; imu.gz=0;
  }
  // A disconnected or reset sensor must be configured again, but only while
  // the robot is stopped; bnoBegin() intentionally never blocks a match.
  if(imu.failures>=10) imu.ready=false;
}
void pollBno(uint32_t now) {
  if(!imu.ready || now-lastImu<10) return;
  lastImu=now;
  uint8_t linear[4],gyro[2];
  if(!bnoRead(BNO_LINEAR_ACCEL_X_LSB,linear,4)||!bnoRead(BNO_GYRO_Z_LSB,gyro,2)) { imuFailure(); return; }
  const float rawAx=i16(linear)/100.0f, rawAy=i16(linear+2)/100.0f, rawGz=i16(gyro)/16.0f;
  if(!imu.hasSample) { imu.ax=rawAx; imu.ay=rawAy; imu.gz=rawGz; imu.hasSample=true; }
  else {
    constexpr float alpha=0.35f;
    imu.ax+=alpha*(rawAx-imu.ax); imu.ay+=alpha*(rawAy-imu.ay); imu.gz+=alpha*(rawGz-imu.gz);
  }
  imu.failures=0; imu.healthy=true; imu.newSample=true; imu.lastGoodAt=now;
}
bool imuUsable(uint32_t now) { return imu.ready&&imu.healthy&&imu.hasSample&&now-imu.lastGoodAt<=IMU_STALE_MS; }

// ------------------------- Calibration and lines --------------------------
uint8_t linePin(uint8_t i) {
  const uint8_t pins[3]={LINE_FC,LINE_RL,LINE_RR};
  return pins[i];
}
uint8_t whiteCalibrationFlag(uint8_t i) {
  const uint8_t flags[3]={CAL_WHITE_FC,CAL_WHITE_RL,CAL_WHITE_RR};
  return flags[i];
}
bool calibrationValid() {
  if(cal.magic!=CAL_MAGIC||cal.version!=CAL_VERSION||cal.captured!=CAL_ALL) return false;
  for(uint8_t i=0;i<3;i++) if(abs((int)cal.black[i]-(int)cal.white[i])<MIN_CAL_SPAN) return false;
  return true;
}
void loadCal() {
  EEPROM.get(0,cal);
  if(cal.magic!=CAL_MAGIC||cal.version!=CAL_VERSION) {
    memset(&cal,0,sizeof(cal)); cal.magic=CAL_MAGIC; cal.version=CAL_VERSION;
  }
}
void captureAllCalibration(bool black) {
  uint32_t sum[3]={0,0,0};
  for(uint16_t n=0;n<500;n++) {
    for(uint8_t i=0;i<3;i++) sum[i]+=analogRead(linePin(i));
    delay(2);
  }
  for(uint8_t i=0;i<3;i++) {
    if(black) cal.black[i]=sum[i]/500;
    else cal.white[i]=sum[i]/500;
  }
  if(black) cal.captured=CAL_BLACK;
  else cal.captured|=CAL_WHITE_FC|CAL_WHITE_RL|CAL_WHITE_RR;
  cal.magic=CAL_MAGIC; cal.version=CAL_VERSION;
  EEPROM.put(0,cal);
}
void captureOneWhite(uint8_t i) {
  uint32_t sum=0;
  for(uint16_t n=0;n<500;n++) { sum+=analogRead(linePin(i)); delay(2); }
  cal.white[i]=sum/500;
  cal.captured|=whiteCalibrationFlag(i);
  cal.magic=CAL_MAGIC; cal.version=CAL_VERSION;
  EEPROM.put(0,cal);
}
void printCal() {
  Serial.println(F("sensor,black,white,difference"));
  const char* names[3]={"front_center","rear_left","rear_right"};
  for(uint8_t i=0;i<3;i++) {
    Serial.print(names[i]);Serial.print(',');Serial.print(cal.black[i]);Serial.print(',');
    Serial.print(cal.white[i]);Serial.print(',');Serial.println(abs((int)cal.black[i]-(int)cal.white[i]));
  }
  Serial.print(F("calibration=")); Serial.println(calibrationValid()?F("VALID"):F("INVALID - robot will not arm"));
}
bool isWhite(uint8_t i,uint16_t raw) {
  if(!calibrationValid()) return false;
  const int sample=raw, span=(int)cal.black[i]-(int)cal.white[i];
  const int trigger=cal.white[i]+span*35/100;
  const int clear=cal.white[i]+span*58/100;
  if(span>0) {
    if(!whiteState[i]&&sample<=trigger) whiteState[i]=true;
    else if(whiteState[i]&&sample>=clear) whiteState[i]=false;
  } else {
    if(!whiteState[i]&&sample>=trigger) whiteState[i]=true;
    else if(whiteState[i]&&sample<=clear) whiteState[i]=false;
  }
  return whiteState[i];
}
uint8_t edgeBits(uint16_t fc,uint16_t rl,uint16_t rr) {
  uint8_t bits=EDGE_NONE;
  if(isWhite(0,fc)) bits|=EDGE_FC;
  if(isWhite(1,rl)) bits|=EDGE_RL;
  if(isWhite(2,rr)) bits|=EDGE_RR;
  return bits;
}

// -------------------------- Filtered IR sensing ---------------------------
bool rawIr(uint8_t pin) { return digitalRead(pin)==IR_DETECTED_LEVEL; }
void updateIrFilter(IrFilter& filter,bool detected) {
  if(detected) { if(filter.score<4) filter.score++; }
  else if(filter.score>0) filter.score--;
  if(filter.score>=3) filter.state=true;
  else if(filter.score<=1) filter.state=false;
}
void sampleIr(uint32_t now) {
  if(now-lastIrSample<1) return;
  lastIrSample=now;
  const uint8_t pins[5]={IR_FL,IR_FC,IR_FR,IR_L,IR_R};
  for(uint8_t i=0;i<5;i++) updateIrFilter(irFilters[i],rawIr(pins[i]));
}
Opponent opponentOf(bool fl,bool fc,bool fr,bool left,bool right) {
  if(fc) {
    if(fl&&!fr) return OPP_FRONT_LEFT;
    if(fr&&!fl) return OPP_FRONT_RIGHT;
    return OPP_FRONT;
  }
  if(fl&&fr) return OPP_FRONT;
  if(fl) return OPP_FRONT_LEFT;
  if(fr) return OPP_FRONT_RIGHT;
  if(left&&right) return OPP_AMBIGUOUS;
  if(left) return OPP_LEFT;
  if(right) return OPP_RIGHT;
  return OPP_NONE;
}

// ----------------------------- Edge safety --------------------------------
bool opponentSuggestsLeftTurn(Opponent opponent) {
  if(opponent==OPP_RIGHT||opponent==OPP_FRONT_RIGHT) return true;
  if(opponent==OPP_LEFT||opponent==OPP_FRONT_LEFT) return false;
  return searchLeft;
}
Command edgeEscapeFor(uint8_t bits,Opponent opponent) {
  (void)opponent;
  if(bits==(EDGE_FC|EDGE_RL|EDGE_RR)) return Command{0,0,ACT_EDGE_ESCAPE};
  if(bits==(EDGE_FC|EDGE_RL)) return turnRightCommand(EDGE_MIXED_TURN,ACT_EDGE_ESCAPE);
  if(bits==(EDGE_FC|EDGE_RR)) return turnLeftCommand(EDGE_MIXED_TURN,ACT_EDGE_ESCAPE);
  if(bits==EDGE_FC) return Command{-255,-255,ACT_EDGE_ESCAPE};
  if(bits==EDGE_RL) return Command{255,125,ACT_EDGE_ESCAPE};
  if(bits==EDGE_RR) return Command{125,255,ACT_EDGE_ESCAPE};
  return Command{255,255,ACT_EDGE_ESCAPE};
}
Command recoveryFor(uint8_t bits,Opponent opponent) {
  if(bits==EDGE_RL||bits==(EDGE_FC|EDGE_RL)) return turnRightCommand(165,ACT_EDGE_RECOVER);
  if(bits==EDGE_RR||bits==(EDGE_FC|EDGE_RR)) return turnLeftCommand(165,ACT_EDGE_RECOVER);
  return opponentSuggestsLeftTurn(opponent)?turnLeftCommand(165,ACT_EDGE_RECOVER)
                                             :turnRightCommand(165,ACT_EDGE_RECOVER);
}
bool edgeOverride(uint8_t bits,Opponent opponent,uint32_t now,Command& out) {
  if(bits!=EDGE_NONE) {
    // Never resume a contact dash after an edge interruption.
    pushTurnUntil=0; pushDashUntil=0;
    edgeActive=true; edgeRecovering=false; edgeLast=bits; edgeLastSeenAt=now;
    edgeLastCommand=edgeEscapeFor(bits,opponent); edgeRecoveryCommand=recoveryFor(bits,opponent);
    out=edgeLastCommand;
    return true;
  }
  if(!edgeActive) return false;
  if(now-edgeLastSeenAt<EDGE_CLEAR_HOLD_MS) { out=edgeLastCommand; return true; }
  if(!edgeRecovering) { edgeRecovering=true; edgeRecoveryUntil=now+EDGE_RECOVERY_MS; }
  if((int32_t)(edgeRecoveryUntil-now)>0) { out=edgeRecoveryCommand; return true; }
  edgeActive=false; edgeRecovering=false; edgeLast=EDGE_NONE;
  return false;
}

// ------------------------- Push/contact detector --------------------------
void integrateScore(uint8_t& score,bool evidence) {
  if(evidence) score=min((uint8_t)PUSH_SCORE_MAX,(uint8_t)(score+2));
  else if(score>0) score--;
}
void resetPushDetector() {
  frontPushScore=leftPushScore=rightPushScore=yawPushScore=0;
  frontContactSince=0; imu.newSample=false; lastPushCause=PUSH_NONE;
  pushTurnUntil=pushDashUntil=pushCooldownUntil=0;
}
PushCause detectPush(bool fl,bool fc,bool fr,bool left,bool right,uint32_t now) {
  const bool front=fl||fc||fr;
  const uint8_t frontCount=(fl?1:0)+(fc?1:0)+(fr?1:0);
  const bool forwardIntent=lastApplied.left>150&&lastApplied.right>150;
  const bool straightIntent=forwardIntent&&abs(lastApplied.left-lastApplied.right)<45;
  if(frontCount>=2&&forwardIntent) {
    if(frontContactSince==0) frontContactSince=now;
  } else frontContactSince=0;
  if(imu.newSample) {
    imu.newSample=false;
    const bool usable=imuUsable(now);
    integrateScore(frontPushScore,usable&&front&&forwardIntent&&imu.ax<-AXIAL_IMPACT_MS2);
    integrateScore(rightPushScore,usable&&right&&imu.ay>SIDE_PUSH_MS2);
    integrateScore(leftPushScore,usable&&left&&imu.ay<-SIDE_PUSH_MS2);
    integrateScore(yawPushScore,usable&&front&&straightIntent&&fabs(imu.gz)>UNEXPECTED_YAW_DPS);
  }
  if((int32_t)(pushCooldownUntil-now)>0) return PUSH_NONE;
  if(rightPushScore>=PUSH_SCORE_TRIGGER) return PUSH_FROM_RIGHT;
  if(leftPushScore>=PUSH_SCORE_TRIGGER) return PUSH_FROM_LEFT;
  if(frontPushScore>=PUSH_SCORE_TRIGGER) return PUSH_FRONT_IMPACT;
  if(yawPushScore>=PUSH_SCORE_TRIGGER) return PUSH_UNEXPECTED_YAW;
  if(frontContactSince&&now-frontContactSince>=STALEMATE_MS) return PUSH_STALEMATE;
  return PUSH_NONE;
}
void beginPushEscape(PushCause cause,bool leftSeen,bool rightSeen,uint32_t now) {
  lastPushCause=cause;
  if(cause==PUSH_FROM_RIGHT) pushTurnLeft=true;
  else if(cause==PUSH_FROM_LEFT) pushTurnLeft=false;
  else if(rightSeen&&!leftSeen) pushTurnLeft=true;
  else if(leftSeen&&!rightSeen) pushTurnLeft=false;
  else if(imu.gz>20) pushTurnLeft=false;
  else if(imu.gz<-20) pushTurnLeft=true;
  else pushTurnLeft=!pushTurnLeft;
  pushTurnUntil=now+PUSH_TURN_MS;
  pushDashUntil=pushTurnUntil+PUSH_DASH_MS;
  pushCooldownUntil=pushDashUntil+PUSH_COOLDOWN_MS;
  frontContactSince=0;
  frontPushScore=leftPushScore=rightPushScore=yawPushScore=0;
}
Command pushEscapeCommand(uint32_t now) {
  if((int32_t)(pushTurnUntil-now)>0) {
    return pushTurnLeft?Command{-PUSH_TURN_REVERSE,PUSH_TURN_FAST,ACT_PUSH_TURN_LEFT}
                       :Command{PUSH_TURN_FAST,-PUSH_TURN_REVERSE,ACT_PUSH_TURN_RIGHT};
  }
  if((int32_t)(pushDashUntil-now)>0) return Command{PUSH_DASH,PUSH_DASH,ACT_PUSH_DASH};
  return Command{0,0,ACT_STOP};
}

// ---------------------------- Normal policy -------------------------------
Command policy(Opponent opponent,bool fl,bool fc,bool fr,bool left,bool right,uint32_t now) {
  if((int32_t)(pushDashUntil-now)>0) return pushEscapeCommand(now);
  const PushCause cause=detectPush(fl,fc,fr,left,right,now);
  if(cause!=PUSH_NONE) { beginPushEscape(cause,left,right,now); return pushEscapeCommand(now); }
  switch(opponent) {
    case OPP_FRONT: return Command{ATTACK,ATTACK,ACT_ATTACK};
    case OPP_FRONT_LEFT:
      searchLeft=true;
      return fc?Command{TRACK_CENTER,ATTACK,ACT_CURVE_LEFT}:Command{TRACK_SLOW,TRACK_FAST,ACT_CURVE_LEFT};
    case OPP_FRONT_RIGHT:
      searchLeft=false;
      return fc?Command{ATTACK,TRACK_CENTER,ACT_CURVE_RIGHT}:Command{TRACK_FAST,TRACK_SLOW,ACT_CURVE_RIGHT};
    case OPP_LEFT: searchLeft=true; return turnLeftCommand(SEARCH,ACT_TRACK_LEFT);
    case OPP_RIGHT: searchLeft=false; return turnRightCommand(SEARCH,ACT_TRACK_RIGHT);
    case OPP_AMBIGUOUS: return searchLeft?turnLeftCommand(110,ACT_TRACK_LEFT):turnRightCommand(110,ACT_TRACK_RIGHT);
    default: return searchLeft?turnLeftCommand(SEARCH,ACT_SEARCH_LEFT):turnRightCommand(SEARCH,ACT_SEARCH_RIGHT);
  }
}

// ---------------------------- Console/start -------------------------------
void resetMatchState() {
  edgeActive=false; edgeRecovering=false; edgeLast=EDGE_NONE;
  resetPushDetector(); stopMotors();
}
void console() {
  if(!Serial.available()) return;
  const char c=toupper(Serial.read());
  if(c=='B'||c=='W') {
    if(requested||running) { Serial.println(F("Calibration refused: make START inactive first.")); return; }
    Serial.println(c=='B'?F("Black capture: hold all three line sensors on black for 1 second.")
                         :F("White capture: hold all three line sensors on a matching white surface for 1 second."));
    captureAllCalibration(c=='B'); printCal();
  } else if(c>='1'&&c<='3') {
    if(requested||running) { Serial.println(F("Calibration refused: make START inactive first.")); return; }
    const uint8_t index=c-'1';
    const char* names[3]={"front-middle","rear-left","rear-right"};
    Serial.print(F("White capture for ")); Serial.print(names[index]); Serial.println(F(": hold only this sensor on the ring border."));
    captureOneWhite(index); printCal();
  } else if(c=='P') printCal();
  else if(c=='L') {
    logging=!logging;
    Serial.println(logging?F("logging=on"):F("logging=off"));
    if(logging) Serial.println(F("ms,line_fc,line_rl,line_rr,ir_fl,ir_fc,ir_fr,ir_left,ir_right,AX,AY,GZ,edges,opponent,action,push_cause"));
  }
  else if(c=='I') {
    Serial.print(F("BNO055="));
    if(imuUsable(millis())) { Serial.print(F("healthy 0x")); Serial.println(imu.address,HEX); }
    else if(imu.ready) Serial.println(F("configured but data unhealthy"));
    else Serial.println(F("missing"));
  }
}
void handleStart(uint32_t now) {
  const bool startSignal=digitalRead(START_PIN)==START_ACTIVE_LEVEL;
  if(startSignal&&!startPrevious) {
    if(running&&localStartLatched) {
      requested=false; running=false; localStartLatched=false; resetMatchState();
      Serial.println(F("Stopped by second START press."));
    } else if(!running&&!armPending) {
      if(!calibrationValid()) {
        requested=false; stopMotors();
        Serial.println(F("START REFUSED: calibration invalid. Run B then 1,2,3 (or W), then retry."));
      } else {
        requested=true; localStartLatched=false; resetMatchState(); armPending=true;
        startReadyAt=now+START_DELAY_MS;
        Serial.println(F("Start accepted. Release button; motors arm in 5 seconds."));
      }
    }
  }
  if(!startSignal&&startPrevious) {
    if(armPending) localStartLatched=true;
    else if(running&&!localStartLatched) {
      requested=false; running=false; resetMatchState();
      Serial.println(F("Stopped by MicroStart signal."));
    }
  }
  startPrevious=startSignal;
  if(armPending&&!running&&(int32_t)(now-startReadyAt)>=0) {
    running=true; armPending=false; Serial.println(F("GO: motors active."));
  }
}

void setup() {
  pinMode(LEFT_PWM,OUTPUT); pinMode(LEFT_DIR,OUTPUT); pinMode(RIGHT_PWM,OUTPUT); pinMode(RIGHT_DIR,OUTPUT); stopMotors();
  pinMode(START_PIN,INPUT); pinMode(IR_FL,INPUT_PULLUP); pinMode(IR_FC,INPUT_PULLUP);
  pinMode(IR_FR,INPUT_PULLUP); pinMode(IR_L,INPUT_PULLUP); pinMode(IR_R,INPUT_PULLUP);
  loadCal(); Serial.begin(115200); delay(700);
  const bool bno=bnoBegin(); lastBnoRetry=millis();
  Serial.print(F("XMotion Match Full. BNO055="));
  if(bno) { Serial.print(F("configured 0x")); Serial.println(imu.address,HEX); }
  else Serial.println(F("MISSING; normal and edge rules work, push detection degraded"));
  printCal();
  Serial.println(F("Commands: B=all black W=all white 1=front white 2=rear-left white 3=rear-right white P=print L=log I=IMU"));
}

void loop() {
  const uint32_t now=millis();
  handleStart(now);
  if(!imu.ready&&!requested&&!running&&now-lastBnoRetry>=BNO_RETRY_MS) {
    lastBnoRetry=now;
    if(bnoBegin()) Serial.println(F("BNO055 reconnected."));
  }
  pollBno(now); sampleIr(now);
  const uint16_t lineFc=analogRead(LINE_FC), lineRl=analogRead(LINE_RL), lineRr=analogRead(LINE_RR);
  const bool irFl=irFilters[0].state, irFc=irFilters[1].state, irFr=irFilters[2].state;
  const bool irLeft=irFilters[3].state, irRight=irFilters[4].state;
  const uint8_t edges=edgeBits(lineFc,lineRl,lineRr);
  const Opponent opponent=opponentOf(irFl,irFc,irFr,irLeft,irRight);
  Command command{0,0,ACT_STOP};
  if(running&&!edgeOverride(edges,opponent,now,command)) command=policy(opponent,irFl,irFc,irFr,irLeft,irRight,now);
  if(running) drive(command); else stopMotors();
  console();
  if(logging&&now-lastLog>=20) {
    lastLog=now;
    Serial.print(now);Serial.print(',');Serial.print(lineFc);Serial.print(',');Serial.print(lineRl);Serial.print(',');Serial.print(lineRr);Serial.print(',');
    Serial.print(irFl);Serial.print(',');Serial.print(irFc);Serial.print(',');Serial.print(irFr);Serial.print(',');
    Serial.print(irLeft);Serial.print(',');Serial.print(irRight);Serial.print(',');
    Serial.print(imu.ax,2);Serial.print(',');Serial.print(imu.ay,2);Serial.print(',');
    Serial.print(imu.gz,1);Serial.print(',');Serial.print(edges);Serial.print(',');Serial.print(opponent);Serial.print(',');
    Serial.print(command.action);Serial.print(',');Serial.println(lastPushCause);
  }
}
