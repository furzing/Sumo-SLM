const fs = require('fs');
const path = require('path');

const outDir = path.join(__dirname, '..', 'ai_concept');
fs.mkdirSync(outDir, { recursive: true });

let seed = 0x58a17c3d;
function random() {
  seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0;
  return seed / 0x100000000;
}
function pick(values) { return values[Math.floor(random() * values.length)]; }

const labels = [
  'SEARCH_LEFT','SEARCH_RIGHT','TURN_LEFT','TURN_RIGHT','CURVE_LEFT',
  'CURVE_RIGHT','ATTACK_LEFT','ATTACK_RIGHT','ATTACK','BREAK_LEFT','BREAK_RIGHT'
];

function sampleFor(label, index) {
  let hl=0, fl=0, fm=0, fr=0, hr=0, last=0, contact=0;
  switch (label) {
    case 'SEARCH_LEFT': last=-1; break;
    case 'SEARCH_RIGHT': last=1; break;
    case 'TURN_LEFT': hl=1; last=-1; break;
    case 'TURN_RIGHT': hr=1; last=1; break;
    case 'CURVE_LEFT': fl=1; last=-1; break;
    case 'CURVE_RIGHT': fr=1; last=1; break;
    case 'ATTACK_LEFT': fl=1; fm=1; last=-1; contact=pick([80,180,350,600]); break;
    case 'ATTACK_RIGHT': fm=1; fr=1; last=1; contact=pick([80,180,350,600]); break;
    case 'ATTACK': {
      const pattern=pick([[0,1,0],[1,0,1],[1,1,1]]);
      [fl,fm,fr]=pattern; last=0; contact=pick([50,150,300,500,750]); break;
    }
    case 'BREAK_LEFT': {
      const pattern=pick([[0,1,1],[1,1,1],[1,0,1]]);
      [fl,fm,fr]=pattern; hr=1; last=1; contact=pick([900,975,1050,1150]); break;
    }
    case 'BREAK_RIGHT': {
      const pattern=pick([[1,1,0],[1,1,1],[1,0,1]]);
      [fl,fm,fr]=pattern; hl=1; last=-1; contact=pick([900,975,1050,1150]); break;
    }
  }
  // Five percent controlled sensor dropout/noise, without changing the label.
  if(random()<0.05 && (fl||fm||fr)) {
    const which=pick(['fl','fm','fr']);
    if(which==='fl') fl=0; else if(which==='fm') fm=0; else fr=0;
  }
  contact=Math.max(0,Math.min(1200,contact+Math.round((random()-0.5)*40)));
  return {hl,fl,fm,fr,hr,line_front:0,line_rear_left:0,line_rear_right:0,
          last_seen:last,contact_ms:contact,label,split:index%5===0?'validation':'train'};
}

const rows=[];
for(const label of labels) for(let i=0;i<80;i++) rows.push(sampleFor(label,i));

const header=['ir_hard_left','ir_front_left','ir_front_middle','ir_front_right',
  'ir_hard_right','line_front','line_rear_left','line_rear_right','last_seen_encoded',
  'contact_ms','label','split'];
const csv=[header.join(',')];
for(const r of rows) csv.push([r.hl,r.fl,r.fm,r.fr,r.hr,r.line_front,r.line_rear_left,
  r.line_rear_right,r.last_seen,r.contact_ms,r.label,r.split].join(','));
fs.writeFileSync(path.join(outDir,'training_data.csv'),csv.join('\n')+'\n');

const featureNames=['ir_hard_left','ir_front_left','ir_front_middle','ir_front_right',
  'ir_hard_right','last_seen_encoded','contact_normalized'];
const vector=r=>[r.hl,r.fl,r.fm,r.fr,r.hr,r.last_seen,r.contact_ms/1200];

// Learn one prototype for every distinct sensor pattern within each tactic.
const groups=new Map();
for(const r of rows.filter(r=>r.split==='train')) {
  const key=[r.label,r.hl,r.fl,r.fm,r.fr,r.hr,r.last_seen].join('|');
  if(!groups.has(key)) groups.set(key,{label:r.label,sum:Array(7).fill(0),count:0});
  const g=groups.get(key),v=vector(r); g.count++;
  for(let i=0;i<v.length;i++) g.sum[i]+=v[i];
}
const scale=1/127;
const prototypes=[...groups.values()].map(g=>({
  label:g.label,
  values_int8:g.sum.map(x=>Math.max(-127,Math.min(127,Math.round((x/g.count)/scale))))
}));

function predict(r) {
  const q=vector(r).map(x=>Math.max(-127,Math.min(127,Math.round(x/scale))));
  let best=null,bestDistance=Infinity;
  for(const p of prototypes) {
    let d=0; for(let i=0;i<q.length;i++) d+=(q[i]-p.values_int8[i])**2;
    if(d<bestDistance){bestDistance=d;best=p.label;}
  }
  return best;
}
const validation=rows.filter(r=>r.split==='validation');
const correct=validation.filter(r=>predict(r)===r.label).length;

const model={
  status:'Concept model trained on generated scenario data; hardware validation is still required',
  model_name:'XumoTacticSelector',
  model_type:'int8_nearest_prototype_classifier',
  input_order:featureNames,
  input_scale:scale,
  input_zero_point:0,
  output_labels:labels,
  prototype_count:prototypes.length,
  prototypes,
  validation:{examples:validation.length,correct,accuracy:correct/validation.length},
  safety_contract:{
    precondition:'all line sensors confirm black',
    model_may_select:'opponent tactics only',
    model_may_not_override:['line-edge escape','start/stop','motor limits'],
    fallback:'deterministic IR policy'
  }
};
fs.writeFileSync(path.join(outDir,'tactic_model_int8.json'),JSON.stringify(model,null,2)+'\n');

const safety=[];
const edgeLabels=['EDGE_REVERSE','EDGE_FORWARD_RIGHT','EDGE_FORWARD_LEFT','EDGE_FORWARD',
  'EDGE_ROTATE_RIGHT','EDGE_ROTATE_LEFT','STOP'];
const edgePatterns=[[1,0,0],[0,1,0],[0,0,1],[0,1,1],[1,1,0],[1,0,1],[1,1,1]];
for(let repeat=0;repeat<15;repeat++) for(let i=0;i<edgePatterns.length;i++) {
  const [lf,lrl,lrr]=edgePatterns[i];
  safety.push([random()<0.5?0:1,random()<0.5?0:1,random()<0.5?0:1,
    random()<0.5?0:1,random()<0.5?0:1,lf,lrl,lrr,edgeLabels[i]].join(','));
}
fs.writeFileSync(path.join(outDir,'safety_validation_data.csv'),
  'ir_hard_left,ir_front_left,ir_front_middle,ir_front_right,ir_hard_right,line_front,line_rear_left,line_rear_right,expected_override\n'+
  safety.join('\n')+'\n');

console.log(JSON.stringify({rows:rows.length,prototypes:prototypes.length,
  validation_accuracy:model.validation.accuracy},null,2));
