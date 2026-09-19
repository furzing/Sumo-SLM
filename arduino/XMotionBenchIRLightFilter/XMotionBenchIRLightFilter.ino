/*
  FALLBACK A: XMotion Mega V2, five JS40F IR sensors only.
  Arduino IDE board: Arduino Leonardo. No external library is required.

  IR: D0=hard-left, D4=hard-right, D1=front-left, D14=front-middle,
      D12=front-right
  Motors: left D9 PWM/D5 DIR, right D10 PWM/D13 DIR
  Start/MicroStart: D11 active HIGH, followed by a five-second delay

  WARNING: This version has NO white-border detection. It cannot prevent the
  robot from driving off the ring. Use it for raised-wheel/contained testing,
  or only if you consciously accept that competition risk.
*/

#include <Arduino.h>

constexpr uint8_t IR_FL=1, IR_FC=14, IR_FR=12, IR_L=0, IR_R=4, START_PIN=11;
constexpr uint8_t LEFT_PWM=9, LEFT_DIR=5, RIGHT_PWM=10, RIGHT_DIR=13;
constexpr uint8_t STATUS_LED=A3;
constexpr uint8_t START_ACTIVE_LEVEL=HIGH;
constexpr uint8_t IR_DETECTED_LEVEL=HIGH;
// Verified on the assembled robot: the installed motor wiring is reversed
// relative to the controller's positive-command convention.
constexpr bool LEFT_INVERTED=true, RIGHT_INVERTED=true;
constexpr uint32_t START_DELAY_MS=5000;
constexpr int ATTACK=255, TRACK_FAST=210, TRACK_CENTER=165, TRACK_SLOW=78, SEARCH=145;

enum Opponent:uint8_t {
  OPP_NONE, OPP_FRONT, OPP_FRONT_LEFT, OPP_FRONT_RIGHT,
  OPP_LEFT, OPP_RIGHT, OPP_AMBIGUOUS
};
enum Action:uint8_t {
  ACT_STOP, ACT_SEARCH_LEFT, ACT_SEARCH_RIGHT, ACT_TRACK_LEFT,
  ACT_TRACK_RIGHT, ACT_ATTACK, ACT_CURVE_LEFT, ACT_CURVE_RIGHT
};
struct Command { int left, right; Action action; };
struct TwoSampleFilter { bool state; bool candidate; uint8_t count; };

TwoSampleFilter irFilters[5]{};
bool requested=false, armPending=false, running=false, searchLeft=true, logging=false;
bool startPrevious=false, localStartLatched=false;
uint32_t startReadyAt=0, lastIrSample=0, lastLog=0;

void motor(uint8_t pwm,uint8_t dir,int value,bool inverted) {
  value=constrain(value,-255,255);
  if(inverted) value=-value;
  digitalWrite(dir,value>=0?HIGH:LOW);
  analogWrite(pwm,abs(value));
}
void drive(const Command& command) {
  motor(LEFT_PWM,LEFT_DIR,command.left,LEFT_INVERTED);
  motor(RIGHT_PWM,RIGHT_DIR,command.right,RIGHT_INVERTED);
}
void stopMotors() { analogWrite(LEFT_PWM,0); analogWrite(RIGHT_PWM,0); }
Command turnLeft(int speed,Action action) { return Command{-speed,speed,action}; }
Command turnRight(int speed,Action action) { return Command{speed,-speed,action}; }

bool rawIr(uint8_t pin) { return digitalRead(pin)==IR_DETECTED_LEVEL; }
void updateIrFilter(TwoSampleFilter& filter,bool raw) {
  if(raw==filter.state) { filter.count=0; return; }
  if(filter.count==0||raw!=filter.candidate) {
    filter.candidate=raw; filter.count=1; return;
  }
  if(++filter.count>=2) { filter.state=raw; filter.count=0; }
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
Command policy(Opponent opponent,bool frontCenter) {
  switch(opponent) {
    case OPP_FRONT: return Command{ATTACK,ATTACK,ACT_ATTACK};
    case OPP_FRONT_LEFT:
      searchLeft=true;
      return frontCenter?Command{TRACK_CENTER,ATTACK,ACT_CURVE_LEFT}
                        :Command{TRACK_SLOW,TRACK_FAST,ACT_CURVE_LEFT};
    case OPP_FRONT_RIGHT:
      searchLeft=false;
      return frontCenter?Command{ATTACK,TRACK_CENTER,ACT_CURVE_RIGHT}
                        :Command{TRACK_FAST,TRACK_SLOW,ACT_CURVE_RIGHT};
    case OPP_LEFT: searchLeft=true; return turnLeft(SEARCH,ACT_TRACK_LEFT);
    case OPP_RIGHT: searchLeft=false; return turnRight(SEARCH,ACT_TRACK_RIGHT);
    case OPP_AMBIGUOUS:
      return searchLeft?turnLeft(110,ACT_TRACK_LEFT):turnRight(110,ACT_TRACK_RIGHT);
    default:
      return searchLeft?turnLeft(SEARCH,ACT_SEARCH_LEFT):turnRight(SEARCH,ACT_SEARCH_RIGHT);
  }
}
void handleStart(uint32_t now) {
  const bool startSignal=digitalRead(START_PIN)==START_ACTIVE_LEVEL;
  if(startSignal&&!startPrevious) {
    if(running&&localStartLatched) {
      requested=false; running=false; localStartLatched=false; stopMotors();
      Serial.println(F("Stopped by second START press."));
    } else if(!running&&!armPending) {
      requested=true; localStartLatched=false; armPending=true;
      startReadyAt=now+START_DELAY_MS; stopMotors();
      Serial.println(F("Start accepted. Release button; motors arm in 5 seconds."));
    }
  }
  if(!startSignal&&startPrevious) {
    if(armPending) localStartLatched=true;
    else if(running&&!localStartLatched) {
      requested=false; running=false; stopMotors();
      Serial.println(F("Stopped by MicroStart signal."));
    }
  }
  startPrevious=startSignal;
  if(armPending&&!running&&(int32_t)(now-startReadyAt)>=0) {
    running=true; armPending=false;
    Serial.println(F("GO: motors active."));
  }
}
void updateStatusLed(uint32_t now) {
  if(running) digitalWrite(STATUS_LED,HIGH);
  else if(armPending) digitalWrite(STATUS_LED,((now/200U)&1U)?HIGH:LOW);
  else digitalWrite(STATUS_LED,LOW);
}
void console() {
  if(!Serial.available()) return;
  const char command=toupper(Serial.read());
  if(command=='L') {
    logging=!logging;
    Serial.println(logging?F("logging=on"):F("logging=off"));
    if(logging) Serial.println(F("ms,ir_fl,ir_fc,ir_fr,ir_left,ir_right,opponent,action"));
  } else if(command=='T') {
    Serial.print(F("start_raw="));Serial.print(digitalRead(START_PIN));
    Serial.print(F(" requested="));Serial.print(requested);
    Serial.print(F(" countdown="));Serial.print(armPending);
    Serial.print(F(" local_latch="));Serial.print(localStartLatched);
    Serial.print(F(" running="));Serial.println(running);
  }
}

void setup() {
  pinMode(LEFT_PWM,OUTPUT); pinMode(LEFT_DIR,OUTPUT);
  pinMode(RIGHT_PWM,OUTPUT); pinMode(RIGHT_DIR,OUTPUT); stopMotors();
  pinMode(STATUS_LED,OUTPUT); digitalWrite(STATUS_LED,LOW);
  pinMode(START_PIN,INPUT); pinMode(IR_FL,INPUT_PULLUP);
  pinMode(IR_FC,INPUT_PULLUP); pinMode(IR_FR,INPUT_PULLUP);
  pinMode(IR_L,INPUT_PULLUP); pinMode(IR_R,INPUT_PULLUP);
  Serial.begin(115200); delay(500);
  Serial.println(F("XMotion Bench IR LIGHT FILTER. 2 SAMPLES. NO CALIBRATION. WARNING: NO EDGE PROTECTION."));
  Serial.println(F("Press yellow START on D11. A3 blinks 5 seconds, then stays on. L=log T=start status."));
}
void loop() {
  const uint32_t now=millis();
  handleStart(now); updateStatusLed(now); sampleIr(now);
  // A state change is accepted after two consecutive 1 ms samples agree.
  const bool fl=irFilters[0].state, fc=irFilters[1].state, fr=irFilters[2].state;
  const bool left=irFilters[3].state, right=irFilters[4].state;
  const Opponent opponent=opponentOf(fl,fc,fr,left,right);
  const Command command=running?policy(opponent,fc):Command{0,0,ACT_STOP};
  if(running) drive(command); else stopMotors();
  console();
  if(logging&&now-lastLog>=20) {
    lastLog=now;
    Serial.print(now);Serial.print(',');Serial.print(fl);Serial.print(',');
    Serial.print(fc);Serial.print(',');Serial.print(fr);Serial.print(',');
    Serial.print(left);Serial.print(',');Serial.print(right);Serial.print(',');
    Serial.print(opponent);Serial.print(',');Serial.println(command.action);
  }
}
