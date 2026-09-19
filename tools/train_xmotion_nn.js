"use strict";

const fs = require("fs");
const path = require("path");

// Reproducible synthetic scenario trainer for the XMotion Mega (ATmega32U4).
// The exported inference path is integer-only: Q7 inputs, Q5 weights, Q12 biases.

const ROOT = path.resolve(__dirname, "..");
const OUT = path.join(ROOT, "ai_model");
const ARDUINO_OUT = path.join(ROOT, "arduino", "XMotionMatchAI");
fs.mkdirSync(OUT, { recursive: true });
fs.mkdirSync(ARDUINO_OUT, { recursive: true });

const LABELS = [
  "SEARCH_LEFT", "SEARCH_RIGHT", "TURN_LEFT", "TURN_RIGHT", "CURVE_LEFT",
  "CURVE_RIGHT", "ATTACK_LEFT", "ATTACK_RIGHT", "ATTACK", "BREAK_LEFT", "BREAK_RIGHT"
];
const INPUT_NAMES = ["ir_hard_left", "ir_front_left", "ir_front_middle", "ir_front_right", "ir_hard_right", "last_seen", "contact_time"];
const NI = 7, NH = 12, NO = LABELS.length;
const SAMPLES_PER_CLASS = 600;

let seed = 0x58A32D41;
function random() {
  seed |= 0; seed = (seed + 0x6D2B79F5) | 0;
  let t = seed; t = Math.imul(t ^ (t >>> 15), t | 1);
  t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
  return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
}
function rand(a, b) { return a + (b - a) * random(); }
function pick(a) { return a[Math.floor(random() * a.length)]; }
function clamp(x, lo, hi) { return Math.max(lo, Math.min(hi, x)); }

function score(high = false) {
  return high ? clamp(Math.round(rand(2.7, 4.35)), 0, 4) : clamp(Math.round(rand(-0.25, 1.25)), 0, 4);
}
function makeSample(labelIndex) {
  let s = [score(), score(), score(), score(), score()]; // HL, FL, FM, FR, HR
  let last = random() < 0.5 ? -1 : 1;
  let contactMs = rand(0, 180);
  const hi = i => { s[i] = score(true); };
  switch (labelIndex) {
    case 0: last = -1; break;
    case 1: last = 1; break;
    case 2: hi(0); last = -1; break;
    case 3: hi(4); last = 1; break;
    case 4: hi(1); last = -1; break;
    case 5: hi(3); last = 1; break;
    case 6: hi(1); hi(2); last = -1; contactMs = rand(80, 760); break;
    case 7: hi(2); hi(3); last = 1; contactMs = rand(80, 760); break;
    case 8: {
      const pattern = pick([[2], [1, 3], [1, 2, 3]]);
      for (const i of pattern) hi(i);
      contactMs = rand(80, 760);
      break;
    }
    case 9: hi(1); hi(2); if (random() < 0.75) hi(4); last = -1; contactMs = rand(930, 1400); break;
    case 10: hi(2); hi(3); if (random() < 0.75) hi(0); last = 1; contactMs = rand(930, 1400); break;
  }
  // Robustness augmentation: occasional one-sample IR dropout or spike.
  if (random() < 0.08) s[Math.floor(random() * 5)] = score(random() < 0.5);
  const x = s.map(v => v / 2 - 1);
  x.push(last);
  x.push(clamp(contactMs, 0, 1200) / 600 - 1);
  return { raw: [...s, last, Math.round(contactMs)], x, y: labelIndex };
}

const train = [], validation = [], test = [], allRows = [];
for (let y = 0; y < NO; y++) {
  for (let i = 0; i < SAMPLES_PER_CLASS; i++) {
    const row = makeSample(y);
    const split = i < 420 ? "train" : i < 510 ? "validation" : "test";
    (split === "train" ? train : split === "validation" ? validation : test).push(row);
    allRows.push({ split, ...row });
  }
}
function shuffle(a) {
  for (let i = a.length - 1; i > 0; i--) { const j = Math.floor(random() * (i + 1)); [a[i], a[j]] = [a[j], a[i]]; }
}
shuffle(train); shuffle(validation); shuffle(test);

const datasetHeader = [...INPUT_NAMES.slice(0,5).map(n => `${n}_score`), "last_seen", "contact_ms", "label", "split"];
const datasetCsv = [datasetHeader.join(",")];
for (const r of allRows) datasetCsv.push([...r.raw, LABELS[r.y], r.split].join(","));
fs.writeFileSync(path.join(OUT, "xmotion_scenario_data.csv"), datasetCsv.join("\n") + "\n");

function zeros(n) { return new Float64Array(n); }
function initWeights(n, fanIn) {
  const a = zeros(n), limit = Math.sqrt(6 / fanIn);
  for (let i = 0; i < n; i++) a[i] = rand(-limit, limit);
  return a;
}
let W1 = initWeights(NI * NH, NI + NH), b1 = zeros(NH);
let W2 = initWeights(NH * NO, NH + NO), b2 = zeros(NO);
const params = [W1, b1, W2, b2];
const m = params.map(p => zeros(p.length)), v = params.map(p => zeros(p.length));

function forward(x) {
  const h = zeros(NH), z = zeros(NH), logits = zeros(NO);
  for (let j = 0; j < NH; j++) {
    let a = b1[j]; for (let i = 0; i < NI; i++) a += x[i] * W1[i * NH + j];
    z[j] = a; h[j] = Math.max(0, a);
  }
  for (let k = 0; k < NO; k++) {
    let a = b2[k]; for (let j = 0; j < NH; j++) a += h[j] * W2[j * NO + k];
    logits[k] = a;
  }
  return { h, z, logits };
}
function predictFloat(x) { const l = forward(x).logits; let p=0; for(let k=1;k<NO;k++) if(l[k]>l[p]) p=k; return p; }
function evaluateFloat(data) {
  let correct=0, loss=0;
  for (const r of data) {
    const logits=forward(r.x).logits, mx=Math.max(...logits), ex=Array.from(logits,q=>Math.exp(q-mx));
    const sum=ex.reduce((a,b)=>a+b,0); loss-=Math.log(ex[r.y]/sum+1e-12);
    let p=0; for(let k=1;k<NO;k++) if(logits[k]>logits[p]) p=k;
    correct += p===r.y;
  }
  return { loss: loss/data.length, accuracy: correct/data.length };
}

let adamStep=0, bestLoss=Infinity, best=null, patience=0;
const history=[];
const BATCH=64, MAX_EPOCHS=180;
for (let epoch=1; epoch<=MAX_EPOCHS; epoch++) {
  shuffle(train);
  for (let start=0; start<train.length; start+=BATCH) {
    const batch=train.slice(start,start+BATCH), grads=params.map(p=>zeros(p.length));
    for (const r of batch) {
      const {h,z,logits}=forward(r.x), mx=Math.max(...logits);
      const probs=Array.from(logits,q=>Math.exp(q-mx)); const sum=probs.reduce((a,b)=>a+b,0);
      for(let k=0;k<NO;k++) probs[k]/=sum;
      probs[r.y]-=1;
      for(let j=0;j<NH;j++) for(let k=0;k<NO;k++) grads[2][j*NO+k]+=h[j]*probs[k];
      for(let k=0;k<NO;k++) grads[3][k]+=probs[k];
      const dh=zeros(NH);
      for(let j=0;j<NH;j++) { for(let k=0;k<NO;k++) dh[j]+=W2[j*NO+k]*probs[k]; if(z[j]<=0) dh[j]=0; }
      for(let i=0;i<NI;i++) for(let j=0;j<NH;j++) grads[0][i*NH+j]+=r.x[i]*dh[j];
      for(let j=0;j<NH;j++) grads[1][j]+=dh[j];
    }
    adamStep++;
    const lr=0.008*Math.pow(0.985,epoch-1), beta1=0.9, beta2=0.999;
    for(let g=0;g<params.length;g++) for(let i=0;i<params[g].length;i++) {
      const grad=grads[g][i]/batch.length + (g===0||g===2 ? 0.00015*params[g][i] : 0);
      m[g][i]=beta1*m[g][i]+(1-beta1)*grad; v[g][i]=beta2*v[g][i]+(1-beta2)*grad*grad;
      const mh=m[g][i]/(1-Math.pow(beta1,adamStep)), vh=v[g][i]/(1-Math.pow(beta2,adamStep));
      params[g][i]-=lr*mh/(Math.sqrt(vh)+1e-8);
    }
  }
  const tr=evaluateFloat(train), va=evaluateFloat(validation);
  history.push({epoch,train_loss:tr.loss,train_accuracy:tr.accuracy,validation_loss:va.loss,validation_accuracy:va.accuracy});
  if(va.loss<bestLoss-1e-5) { bestLoss=va.loss; best=params.map(p=>Float64Array.from(p)); patience=0; } else patience++;
  if(patience>=24) break;
}
[W1,b1,W2,b2]=best; params[0]=W1; params[1]=b1; params[2]=W2; params[3]=b2;

function qWeight(x) { return clamp(Math.round(x*32),-127,127); }
function qBias(x) { return Math.round(x*4064); }
const qW1=Array.from(W1,qWeight), qb1=Array.from(b1,qBias), qW2=Array.from(W2,qWeight), qb2=Array.from(b2,qBias);
function predictInt8(x, withMargin=false) {
  const qx=x.map(z=>clamp(Math.round(z*127),-127,127));
  const h=new Int16Array(NH);
  for(let j=0;j<NH;j++) { let acc=qb1[j]; for(let i=0;i<NI;i++) acc+=qx[i]*qW1[i*NH+j]; h[j]=clamp(acc>0?((acc+16)>>5):0,0,32767); }
  const logits=new Int32Array(NO);
  for(let k=0;k<NO;k++) { let acc=qb2[k]; for(let j=0;j<NH;j++) acc+=h[j]*qW2[j*NO+k]; logits[k]=acc; }
  let first=0,second=1; if(logits[second]>logits[first]) [first,second]=[second,first];
  for(let k=2;k<NO;k++) { if(logits[k]>logits[first]) {second=first;first=k;} else if(logits[k]>logits[second]) second=k; }
  return withMargin?{prediction:first,margin:logits[first]-logits[second],logits}:first;
}
function detailedMetrics(data,predictor) {
  const cm=Array.from({length:NO},()=>Array(NO).fill(0)); let correct=0;
  for(const r of data) { const p=predictor(r.x); cm[r.y][p]++; correct+=p===r.y; }
  const perClass=[]; let macroP=0,macroR=0,macroF=0;
  for(let c=0;c<NO;c++) {
    const tp=cm[c][c], fn=cm[c].reduce((a,b)=>a+b,0)-tp, fp=cm.reduce((a,row)=>a+row[c],0)-tp;
    const precision=tp/(tp+fp||1), recall=tp/(tp+fn||1), f1=2*precision*recall/(precision+recall||1);
    perClass.push({label:LABELS[c],support:tp+fn,precision,recall,f1}); macroP+=precision;macroR+=recall;macroF+=f1;
  }
  return {samples:data.length,accuracy:correct/data.length,macro_precision:macroP/NO,macro_recall:macroR/NO,macro_f1:macroF/NO,per_class:perClass,confusion_matrix:cm};
}
const floatValidation=detailedMetrics(validation,predictFloat);
const int8Validation=detailedMetrics(validation,x=>predictInt8(x));
const int8Test=detailedMetrics(test,x=>predictInt8(x));
const correctMargins=validation.map(r=>({ok:predictInt8(r.x,true).prediction===r.y,margin:predictInt8(r.x,true).margin})).filter(x=>x.ok).map(x=>x.margin).sort((a,b)=>a-b);
const marginThreshold=correctMargins[Math.floor(correctMargins.length*0.05)]||0;
let accepted=0,acceptedCorrect=0;
for(const r of test){const p=predictInt8(r.x,true);if(p.margin>=marginThreshold){accepted++;acceptedCorrect+=p.prediction===r.y;}}

const metrics={
  status:"Ready within generated-scenario validation scope",
  dataset:{total:allRows.length,train:train.length,validation:validation.length,test:test.length,classes:NO,split:"stratified 70/15/15; separately generated rows per split"},
  architecture:{inputs:NI,hidden_relu:NH,outputs:NO,parameters:NI*NH+NH+NH*NO+NO,multiply_accumulates:NI*NH+NH*NO,weight_storage_bytes:NI*NH+NH*NO,bias_storage_bytes:4*(NH+NO),activation_ram_bytes:NI+2*NH,quantization:"signed int8 Q7 inputs, signed int8 Q5 weights, int16 Q7 ReLU activations, int32 Q12 biases/accumulators"},
  float_validation:floatValidation,
  int8_validation:int8Validation,
  int8_test:int8Test,
  confidence_gate:{margin_threshold:marginThreshold,test_coverage:accepted/test.length,accepted_accuracy:acceptedCorrect/(accepted||1)},
  limitations:["Scenario data is generated and is not a substitute for real sensor logs.","Reported scores measure recovery of the generated tactical labels, not competition win rate.","White-edge handling is deterministic and outside the neural model."],
  generated_at:new Date().toISOString()
};
fs.writeFileSync(path.join(OUT,"validation_metrics.json"),JSON.stringify(metrics,null,2)+"\n");
fs.writeFileSync(path.join(OUT,"training_history.csv"),"epoch,train_loss,train_accuracy,validation_loss,validation_accuracy\n"+history.map(r=>[r.epoch,r.train_loss,r.train_accuracy,r.validation_loss,r.validation_accuracy].join(",")).join("\n")+"\n");
fs.writeFileSync(path.join(OUT,"confusion_matrix.csv"),"actual\\predicted,"+LABELS.join(",")+"\n"+int8Test.confusion_matrix.map((r,i)=>LABELS[i]+","+r.join(",")).join("\n")+"\n");

function cArray(type,name,a,cols=12){let lines=[];for(let i=0;i<a.length;i+=cols)lines.push("  "+a.slice(i,i+cols).join(", "));return `const ${type} ${name}[${a.length}] PROGMEM = {\n${lines.join(",\n")}\n};`;}
const header=`#pragma once
#include <Arduino.h>
#include <avr/pgmspace.h>

// Generated by tools/train_xmotion_nn.js. Do not hand-edit weights.
constexpr uint8_t XMOTION_NN_INPUTS=${NI};
constexpr uint8_t XMOTION_NN_HIDDEN=${NH};
constexpr uint8_t XMOTION_NN_OUTPUTS=${NO};
constexpr int32_t XMOTION_NN_MARGIN_THRESHOLD=${marginThreshold};
${cArray("int8_t","XMOTION_NN_W1",qW1)}
${cArray("int32_t","XMOTION_NN_B1",qb1)}
${cArray("int8_t","XMOTION_NN_W2",qW2)}
${cArray("int32_t","XMOTION_NN_B2",qb2)}
`;
fs.writeFileSync(path.join(OUT,"xmotion_nn_model.h"),header);
fs.writeFileSync(path.join(ARDUINO_OUT,"xmotion_nn_model.h"),header);
console.log(JSON.stringify({epochs:history.length,float_validation:floatValidation.accuracy,int8_validation:int8Validation.accuracy,int8_test:int8Test.accuracy,macro_f1:int8Test.macro_f1,parameters:metrics.architecture.parameters,marginThreshold,coverage:metrics.confidence_gate.test_coverage},null,2));
