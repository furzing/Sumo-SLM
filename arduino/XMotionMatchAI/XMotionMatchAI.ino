/*
  XMotion Mega V2 hybrid AI: five JS40F IR sensors + three line sensors.
  Arduino IDE board: Arduino Leonardo. No BNO055 and no external library.

  Lines: A4=front-middle ML1, A2=rear-left QTR1A, A1=rear-right QTR1A
  IR: D0=hard-left, D4=hard-right, D1=front-left, D14=front-middle,
      D12=front-right
  Motors: left D9 PWM/D5 DIR, right D10 PWM/D13 DIR
  Start/MicroStart: D11 active HIGH, followed by a five-second delay
*/

#include <Arduino.h>
#include <EEPROM.h>
#include "xmotion_nn_model.h"

constexpr uint8_t LINE_FC=A4, LINE_RL=A2, LINE_RR=A1;
constexpr uint8_t IR_FL=1, IR_FC=14, IR_FR=12, IR_L=0, IR_R=4, START_PIN=11;
constexpr uint8_t LEFT_PWM=9, LEFT_DIR=5, RIGHT_PWM=10, RIGHT_DIR=13;
constexpr uint8_t START_ACTIVE_LEVEL=HIGH;
constexpr uint8_t IR_DETECTED_LEVEL=HIGH;
// Verified on the assembled robot: the installed motor wiring is reversed
// relative to the controller's positive-command convention.
constexpr bool LEFT_INVERTED=true, RIGHT_INVERTED=true;
constexpr uint32_t START_DELAY_MS=5000, EDGE_CLEAR_HOLD_MS=65, EDGE_RECOVERY_MS=100;
constexpr uint32_t STALEMATE_MS=900, BREAK_TURN_MS=180, BREAK_DASH_MS=220, BREAK_COOLDOWN_MS=450;
constexpr int ATTACK=255, TRACK_FAST=210, TRACK_CENTER=165, TRACK_SLOW=78, SEARCH=145;
constexpr int EDGE_MIXED_TURN=180, BREAK_TURN_FAST=240, BREAK_TURN_REVERSE=80, BREAK_DASH=220;
constexpr int MIN_CAL_SPAN=40;

enum EdgeBits:uint8_t { EDGE_NONE=0, EDGE_FC=1, EDGE_RL=2, EDGE_RR=4 };
enum Opponent:uint8_t {
  OPP_NONE, OPP_FRONT, OPP_FRONT_LEFT, OPP_FRONT_RIGHT,
  OPP_LEFT, OPP_RIGHT, OPP_AMBIGUOUS
};
enum Action:uint8_t {
  ACT_STOP, ACT_SEARCH_LEFT, ACT_SEARCH_RIGHT, ACT_TRACK_LEFT, ACT_TRACK_RIGHT,
  ACT_ATTACK, ACT_CURVE_LEFT, ACT_CURVE_RIGHT, ACT_BREAK_LEFT, ACT_BREAK_RIGHT,
  ACT_BREAK_DASH, ACT_EDGE_ESCAPE, ACT_EDGE_RECOVER
};
struct Command { int left, right; Action action; };
struct Calibration { uint16_t black[3]; uint16_t white[3]; uint16_t magic; uint8_t captured; uint8_t version; };
struct IrFilter { uint8_t score; bool state; };
enum NnTactic:uint8_t {
  NN_SEARCH_LEFT, NN_SEARCH_RIGHT, NN_TURN_LEFT, NN_TURN_RIGHT, NN_CURVE_LEFT,
  NN_CURVE_RIGHT, NN_ATTACK_LEFT, NN_ATTACK_RIGHT, NN_ATTACK, NN_BREAK_LEFT, NN_BREAK_RIGHT
};
struct NnResult { uint8_t tactic; int32_t margin; };

constexpr uint16_t CAL_MAGIC=0x585A;
constexpr uint8_t CAL_VERSION=6, CAL_BLACK=1, CAL_WHITE_FC=2, CAL_WHITE_RL=4, CAL_WHITE_RR=8;
constexpr uint8_t CAL_ALL=CAL_BLACK|CAL_WHITE_FC|CAL_WHITE_RL|CAL_WHITE_RR;

Calibration cal{};
IrFilter irFilters[5]{};
bool whiteState[3]{};
bool requested=false, armPending=false, running=false, searchLeft=true, logging=false;
bool startPrevious=false, localStartLatched=false;
bool edgeActive=false, edgeRecovering=false, breakTurnLeft=true;
uint32_t startReadyAt=0, edgeLastSeenAt=0, edgeRecoveryUntil=0;
uint32_t breakTurnUntil=0, breakDashUntil=0, breakCooldownUntil=0, frontContactSince=0;
uint32_t lastIrSample=0, lastLog=0;
uint8_t lastNnTactic=NN_SEARCH_LEFT;
int32_t lastNnMargin=0;
Command lastApplied{0,0,ACT_STOP}, edgeLastCommand{0,0,ACT_STOP}, edgeRecoveryCommand{0,0,ACT_STOP};

void motor(uint8_t pwm,uint8_t dir,int value,bool inverted) {
  value=constrain(value,-255,255);
  if(inverted) value=-value;
  digitalWrite(dir,value>=0?HIGH:LOW);
  analogWrite(pwm,abs(value));
}
void drive(const Command& command) {
  motor(LEFT_PWM,LEFT_DIR,command.left,LEFT_INVERTED);
  motor(RIGHT_PWM,RIGHT_DIR,command.right,RIGHT_INVERTED);
  lastApplied=command;
}
void stopMotors() {
  analogWrite(LEFT_PWM,0); analogWrite(RIGHT_PWM,0);
  lastApplied={0,0,ACT_STOP};
}
Command turnLeft(int speed,Action action) { return Command{-speed,speed,action}; }
Command turnRight(int speed,Action action) { return Command{speed,-speed,action}; }

// -------------------------- Line calibration ------------------------------
uint8_t linePin(uint8_t index) {
  const uint8_t pins[3]={LINE_FC,LINE_RL,LINE_RR};
  return pins[index];
}
uint8_t whiteFlag(uint8_t index) {
  const uint8_t flags[3]={CAL_WHITE_FC,CAL_WHITE_RL,CAL_WHITE_RR};
  return flags[index];
}
bool calibrationValid() {
  if(cal.magic!=CAL_MAGIC||cal.version!=CAL_VERSION||cal.captured!=CAL_ALL) return false;
  for(uint8_t i=0;i<3;i++) if(abs((int)cal.black[i]-(int)cal.white[i])<MIN_CAL_SPAN) return false;
  return true;
}
void loadCalibration() {
  EEPROM.get(0,cal);
  if(cal.magic!=CAL_MAGIC||cal.version!=CAL_VERSION) {
    memset(&cal,0,sizeof(cal)); cal.magic=CAL_MAGIC; cal.version=CAL_VERSION;
  }
}
void saveCalibration() {
  cal.magic=CAL_MAGIC; cal.version=CAL_VERSION; EEPROM.put(0,cal);
}
void captureAll(bool black) {
  uint32_t sums[3]={0,0,0};
  for(uint16_t sample=0;sample<500;sample++) {
    for(uint8_t i=0;i<3;i++) sums[i]+=analogRead(linePin(i));
    delay(2);
  }
  for(uint8_t i=0;i<3;i++) {
    if(black) cal.black[i]=sums[i]/500;
    else cal.white[i]=sums[i]/500;
  }
  if(black) cal.captured=CAL_BLACK;
  else cal.captured|=CAL_WHITE_FC|CAL_WHITE_RL|CAL_WHITE_RR;
  saveCalibration();
}
void captureOneWhite(uint8_t index) {
  uint32_t sum=0;
  for(uint16_t sample=0;sample<500;sample++) { sum+=analogRead(linePin(index)); delay(2); }
  cal.white[index]=sum/500; cal.captured|=whiteFlag(index); saveCalibration();
}
void printCalibration() {
  const char* names[3]={"front_center","rear_left","rear_right"};
  Serial.println(F("sensor,black,white,difference"));
  for(uint8_t i=0;i<3;i++) {
    Serial.print(names[i]);Serial.print(',');Serial.print(cal.black[i]);Serial.print(',');
    Serial.print(cal.white[i]);Serial.print(',');Serial.println(abs((int)cal.black[i]-(int)cal.white[i]));
  }
  Serial.print(F("calibration="));Serial.println(calibrationValid()?F("VALID"):F("INVALID - robot will not arm"));
}
bool isWhite(uint8_t index,uint16_t reading) {
  if(!calibrationValid()) return false;
  const int value=(int)reading;
  const int span=(int)cal.black[index]-(int)cal.white[index];
  const int enter=cal.white[index]+span*35/100;
  const int leave=cal.white[index]+span*58/100;
  if(span>0) {
    if(!whiteState[index]&&value<=enter) whiteState[index]=true;
    else if(whiteState[index]&&value>=leave) whiteState[index]=false;
  } else {
    if(!whiteState[index]&&value>=enter) whiteState[index]=true;
    else if(whiteState[index]&&value<=leave) whiteState[index]=false;
  }
  return whiteState[index];
}
uint8_t readEdges(uint16_t fc,uint16_t rl,uint16_t rr) {
  uint8_t edges=EDGE_NONE;
  if(isWhite(0,fc)) edges|=EDGE_FC;
  if(isWhite(1,rl)) edges|=EDGE_RL;
  if(isWhite(2,rr)) edges|=EDGE_RR;
  return edges;
}

// ---------------------------- IR sensing ----------------------------------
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
bool opponentSuggestsLeft(Opponent opponent) {
  if(opponent==OPP_RIGHT||opponent==OPP_FRONT_RIGHT) return true;
  if(opponent==OPP_LEFT||opponent==OPP_FRONT_LEFT) return false;
  return searchLeft;
}

// ----------------------------- Edge safety --------------------------------
Command edgeEscape(uint8_t edges) {
  if(edges==(EDGE_FC|EDGE_RL|EDGE_RR)) return Command{0,0,ACT_EDGE_ESCAPE};
  if(edges==(EDGE_FC|EDGE_RL)) return turnRight(EDGE_MIXED_TURN,ACT_EDGE_ESCAPE);
  if(edges==(EDGE_FC|EDGE_RR)) return turnLeft(EDGE_MIXED_TURN,ACT_EDGE_ESCAPE);
  if(edges==EDGE_FC) return Command{-255,-255,ACT_EDGE_ESCAPE};
  if(edges==EDGE_RL) return Command{255,125,ACT_EDGE_ESCAPE};
  if(edges==EDGE_RR) return Command{125,255,ACT_EDGE_ESCAPE};
  return Command{255,255,ACT_EDGE_ESCAPE};
}
Command edgeRecovery(uint8_t edges,Opponent opponent) {
  if(edges==EDGE_RL||edges==(EDGE_FC|EDGE_RL)) return turnRight(165,ACT_EDGE_RECOVER);
  if(edges==EDGE_RR||edges==(EDGE_FC|EDGE_RR)) return turnLeft(165,ACT_EDGE_RECOVER);
  return opponentSuggestsLeft(opponent)?turnLeft(165,ACT_EDGE_RECOVER):turnRight(165,ACT_EDGE_RECOVER);
}
bool edgeOverride(uint8_t edges,Opponent opponent,uint32_t now,Command& output) {
  if(edges!=EDGE_NONE) {
    breakTurnUntil=0; breakDashUntil=0; frontContactSince=0;
    edgeActive=true; edgeRecovering=false; edgeLastSeenAt=now;
    edgeLastCommand=edgeEscape(edges); edgeRecoveryCommand=edgeRecovery(edges,opponent);
    output=edgeLastCommand; return true;
  }
  if(!edgeActive) return false;
  if(now-edgeLastSeenAt<EDGE_CLEAR_HOLD_MS) { output=edgeLastCommand; return true; }
  if(!edgeRecovering) { edgeRecovering=true; edgeRecoveryUntil=now+EDGE_RECOVERY_MS; }
  if((int32_t)(edgeRecoveryUntil-now)>0) { output=edgeRecoveryCommand; return true; }
  edgeActive=false; edgeRecovering=false; return false;
}

// -------------------- Quantized neural tactical policy --------------------
Command breakCommand(uint32_t now) {
  if((int32_t)(breakTurnUntil-now)>0)
    return breakTurnLeft?Command{-BREAK_TURN_REVERSE,BREAK_TURN_FAST,ACT_BREAK_LEFT}
                        :Command{BREAK_TURN_FAST,-BREAK_TURN_REVERSE,ACT_BREAK_RIGHT};
  if((int32_t)(breakDashUntil-now)>0) return Command{BREAK_DASH,BREAK_DASH,ACT_BREAK_DASH};
  return Command{0,0,ACT_STOP};
}
int8_t scoreToQ7(uint8_t score) {
  return (int8_t)constrain((int)score*64-127,-127,127);
}
NnResult inferTactic(uint32_t contactMs) {
  int8_t input[XMOTION_NN_INPUTS];
  input[0]=scoreToQ7(irFilters[3].score); // hard-left
  input[1]=scoreToQ7(irFilters[0].score); // front-left
  input[2]=scoreToQ7(irFilters[1].score); // front-middle
  input[3]=scoreToQ7(irFilters[2].score); // front-right
  input[4]=scoreToQ7(irFilters[4].score); // hard-right
  input[5]=searchLeft?-127:127;
  input[6]=(int8_t)constrain((int32_t)min(contactMs,1200UL)*254L/1200L-127L,-127L,127L);
  int16_t hidden[XMOTION_NN_HIDDEN];
  int32_t logits[XMOTION_NN_OUTPUTS];
  for(uint8_t j=0;j<XMOTION_NN_HIDDEN;j++) {
    int32_t acc=pgm_read_dword(&XMOTION_NN_B1[j]);
    for(uint8_t i=0;i<XMOTION_NN_INPUTS;i++)
      acc+=(int16_t)input[i]*(int8_t)pgm_read_byte(&XMOTION_NN_W1[i*XMOTION_NN_HIDDEN+j]);
    hidden[j]=acc>0?(int16_t)min((acc+16L)>>5,32767L):0;
  }
  for(uint8_t k=0;k<XMOTION_NN_OUTPUTS;k++) {
    int32_t acc=pgm_read_dword(&XMOTION_NN_B2[k]);
    for(uint8_t j=0;j<XMOTION_NN_HIDDEN;j++)
      acc+=(int32_t)hidden[j]*(int8_t)pgm_read_byte(&XMOTION_NN_W2[j*XMOTION_NN_OUTPUTS+k]);
    logits[k]=acc;
  }
  uint8_t best=0,second=1;
  if(logits[second]>logits[best]) { uint8_t t=best;best=second;second=t; }
  for(uint8_t k=2;k<XMOTION_NN_OUTPUTS;k++) {
    if(logits[k]>logits[best]) { second=best;best=k; }
    else if(logits[k]>logits[second]) second=k;
  }
  return NnResult{best,logits[best]-logits[second]};
}
Command deterministicFallback(Opponent opponent,bool fc) {
  switch(opponent) {
    case OPP_FRONT: return Command{ATTACK,ATTACK,ACT_ATTACK};
    case OPP_FRONT_LEFT: searchLeft=true; return fc?Command{TRACK_CENTER,ATTACK,ACT_CURVE_LEFT}:Command{TRACK_SLOW,TRACK_FAST,ACT_CURVE_LEFT};
    case OPP_FRONT_RIGHT: searchLeft=false; return fc?Command{ATTACK,TRACK_CENTER,ACT_CURVE_RIGHT}:Command{TRACK_FAST,TRACK_SLOW,ACT_CURVE_RIGHT};
    case OPP_LEFT: searchLeft=true; return turnLeft(SEARCH,ACT_TRACK_LEFT);
    case OPP_RIGHT: searchLeft=false; return turnRight(SEARCH,ACT_TRACK_RIGHT);
    default: return searchLeft?turnLeft(SEARCH,ACT_SEARCH_LEFT):turnRight(SEARCH,ACT_SEARCH_RIGHT);
  }
}
Command policy(Opponent opponent,bool fl,bool fc,bool fr,uint32_t now) {
  if((int32_t)(breakDashUntil-now)>0) return breakCommand(now);
  const uint8_t frontCount=(fl?1:0)+(fc?1:0)+(fr?1:0);
  if(frontCount>=2) { if(frontContactSince==0) frontContactSince=now; }
  else frontContactSince=0;
  const NnResult nn=inferTactic(frontContactSince?now-frontContactSince:0);
  lastNnTactic=nn.tactic; lastNnMargin=nn.margin;
  if(nn.margin<XMOTION_NN_MARGIN_THRESHOLD) return deterministicFallback(opponent,fc);
  if((nn.tactic==NN_BREAK_LEFT||nn.tactic==NN_BREAK_RIGHT)&&(int32_t)(breakCooldownUntil-now)<=0) {
    breakTurnLeft=nn.tactic==NN_BREAK_LEFT;
    breakTurnUntil=now+BREAK_TURN_MS; breakDashUntil=breakTurnUntil+BREAK_DASH_MS;
    breakCooldownUntil=breakDashUntil+BREAK_COOLDOWN_MS; frontContactSince=0;
    return breakCommand(now);
  }
  switch(nn.tactic) {
    case NN_SEARCH_LEFT: searchLeft=true; return turnLeft(SEARCH,ACT_SEARCH_LEFT);
    case NN_SEARCH_RIGHT: searchLeft=false; return turnRight(SEARCH,ACT_SEARCH_RIGHT);
    case NN_TURN_LEFT: searchLeft=true; return turnLeft(SEARCH,ACT_TRACK_LEFT);
    case NN_TURN_RIGHT: searchLeft=false; return turnRight(SEARCH,ACT_TRACK_RIGHT);
    case NN_CURVE_LEFT: searchLeft=true; return Command{TRACK_SLOW,TRACK_FAST,ACT_CURVE_LEFT};
    case NN_CURVE_RIGHT: searchLeft=false; return Command{TRACK_FAST,TRACK_SLOW,ACT_CURVE_RIGHT};
    case NN_ATTACK_LEFT: searchLeft=true; return Command{TRACK_CENTER,ATTACK,ACT_CURVE_LEFT};
    case NN_ATTACK_RIGHT: searchLeft=false; return Command{ATTACK,TRACK_CENTER,ACT_CURVE_RIGHT};
    case NN_ATTACK: return Command{ATTACK,ATTACK,ACT_ATTACK};
    default: return deterministicFallback(opponent,fc);
  }
}

void resetMatch() {
  edgeActive=false; edgeRecovering=false; frontContactSince=0;
  breakTurnUntil=breakDashUntil=breakCooldownUntil=0; stopMotors();
}
void handleStart(uint32_t now) {
  const bool startSignal=digitalRead(START_PIN)==START_ACTIVE_LEVEL;
  if(startSignal&&!startPrevious) {
    if(running&&localStartLatched) {
      requested=false; running=false; localStartLatched=false; resetMatch();
      Serial.println(F("Stopped by second START press."));
    } else if(!running&&!armPending) {
      if(!calibrationValid()) {
        requested=false; stopMotors();
        Serial.println(F("START REFUSED: run B then 1,2,3 (or W), then retry."));
      } else {
        requested=true; localStartLatched=false; resetMatch(); armPending=true;
        startReadyAt=now+START_DELAY_MS;
        Serial.println(F("Start accepted. Release button; motors arm in 5 seconds."));
      }
    }
  }
  if(!startSignal&&startPrevious) {
    if(armPending) localStartLatched=true;
    else if(running&&!localStartLatched) {
      requested=false; running=false; resetMatch();
      Serial.println(F("Stopped by MicroStart signal."));
    }
  }
  startPrevious=startSignal;
  if(armPending&&!running&&(int32_t)(now-startReadyAt)>=0) {
    running=true; armPending=false; Serial.println(F("GO: motors active."));
  }
}
void console() {
  if(!Serial.available()) return;
  const char command=toupper(Serial.read());
  if(command=='B'||command=='W') {
    if(requested||running) { Serial.println(F("Calibration refused: make START inactive.")); return; }
    captureAll(command=='B'); printCalibration();
  } else if(command>='1'&&command<='3') {
    if(requested||running) { Serial.println(F("Calibration refused: make START inactive.")); return; }
    captureOneWhite(command-'1'); printCalibration();
  } else if(command=='P') printCalibration();
  else if(command=='L') {
    logging=!logging; Serial.println(logging?F("logging=on"):F("logging=off"));
    if(logging) Serial.println(F("ms,line_fc,line_rl,line_rr,ir_fl,ir_fc,ir_fr,ir_left,ir_right,edges,opponent,action,nn_tactic,nn_margin"));
  }
}

void setup() {
  pinMode(LEFT_PWM,OUTPUT); pinMode(LEFT_DIR,OUTPUT);
  pinMode(RIGHT_PWM,OUTPUT); pinMode(RIGHT_DIR,OUTPUT); stopMotors();
  pinMode(START_PIN,INPUT); pinMode(IR_FL,INPUT_PULLUP);
  pinMode(IR_FC,INPUT_PULLUP); pinMode(IR_FR,INPUT_PULLUP);
  pinMode(IR_L,INPUT_PULLUP); pinMode(IR_R,INPUT_PULLUP);
  loadCalibration(); Serial.begin(115200); delay(500);
  Serial.println(F("XMotion Hybrid AI v1. B,1,2,3,P calibrate; L logs."));
  printCalibration();
}
void loop() {
  const uint32_t now=millis();
  handleStart(now); sampleIr(now);
  const uint16_t lineFc=analogRead(LINE_FC), lineRl=analogRead(LINE_RL), lineRr=analogRead(LINE_RR);
  const bool fl=irFilters[0].state, fc=irFilters[1].state, fr=irFilters[2].state;
  const bool left=irFilters[3].state, right=irFilters[4].state;
  const uint8_t edges=readEdges(lineFc,lineRl,lineRr);
  const Opponent opponent=opponentOf(fl,fc,fr,left,right);
  Command command{0,0,ACT_STOP};
  if(running&&!edgeOverride(edges,opponent,now,command)) command=policy(opponent,fl,fc,fr,now);
  if(running) drive(command); else stopMotors();
  console();
  if(logging&&now-lastLog>=20) {
    lastLog=now;
    Serial.print(now);Serial.print(',');Serial.print(lineFc);Serial.print(',');Serial.print(lineRl);Serial.print(',');
    Serial.print(lineRr);Serial.print(',');Serial.print(fl);Serial.print(',');Serial.print(fc);Serial.print(',');
    Serial.print(fr);Serial.print(',');Serial.print(left);Serial.print(',');Serial.print(right);Serial.print(',');
    Serial.print(edges);Serial.print(',');Serial.print(opponent);Serial.print(',');Serial.print(command.action);Serial.print(',');
    Serial.print(lastNnTactic);Serial.print(',');Serial.println(lastNnMargin);
  }
}
