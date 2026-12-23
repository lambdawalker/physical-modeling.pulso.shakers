// SPDX-License-Identifier: MIT
// Exercise native-owned hand metadata and view state through the real Wasm UI.
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import assert from 'node:assert/strict';
const root=path.resolve(process.argv[2]);
const {default:create}=await import(pathToFileURL(path.join(root,'editor.js')));
let state;const writes=[],auditions=[];
const editor=await create({wasmBinary:fs.readFileSync(path.join(root,'editor.wasm')),onLayout:x=>state=x,onParameter:(...args)=>writes.push(args),onPiano(){},onMidi(){},onState:(key,value)=>{if(key==='executionPreview')auditions.push(value.split(' ').map(Number));}});
const layout=()=>editor._pulso_ui_layout(0),action=(id,value=0,other=0)=>{editor._pulso_ui_action(id,value,other);layout();};
editor._pulso_ui_init(1120,800,48000);editor._pulso_ui_layout(1);
const initial=[{name:'Maraca Large',code:'MAR LG'},{name:'Maraca Medium',code:'MAR MD'}];
assert.deepEqual(state.slots,initial);
assert.equal(state.count,2);assert.equal(state.max,2);
assert.equal(state.camera.vibration,true);assert.equal(state.camera.hands,undefined);
assert.equal(state.aim,undefined,'Shaker motion has no strike surface');
action(2,0);assert.deepEqual(state.slots[0],{name:'Cabasa Mini',code:'CAB MI'});assert.deepEqual(state.slots[1],initial[1]);
action(0,1);assert.equal(state.slot,1);assert.equal(state.profile,10);
action(2,15);assert.deepEqual(state.slots[1],{name:'Studio Grain',code:'ST GR'});
// Automation updates the other hand without rebuilding the selected catalog.
editor._pulso_ui_parameter(16,1);layout();assert.deepEqual(state.slots[0],{name:'Cabasa Steel',code:'CAB ST'});
for(const count of [0,1,3,13]){action(1,count);assert.equal(state.count,2);assert.equal(state.slots.length,2);}
action(0,9);assert.equal(state.slot,1);assert.equal(state.count,2);
action(80,0);assert.deepEqual(state.slots,initial);
action(10);assert.equal(state.camera.vibration,false);
// Workspace tools start at y=66, 18 px above the source strip.
editor._pulso_ui_mouse(141,84,1,1,0);editor._pulso_ui_mouse(141,84,1,0,0);layout();
assert.equal(state.camera.vibration,true,'Native Motion and HTML Vibration share state');
// The complete native browser adapter must refresh the scene guide and route
// a clicked shaker to its isolated current draft, without parameter writes.
editor._pulso_ui_scene_mode(1);action(20,36);const bankWrites=writes.length;
const travel=state.key.specs.findIndex(s=>s.name==='Travel');assert(travel>=0);
for(const hand of [0,1]){
 action(21,hand,state.key.profile);action(24,travel,hand?73:81);action(31,1);editor._pulso_ui_frame();
 const count=auditions.length,x=hand?444:216;
 editor._pulso_ui_mouse(x,283,1,1,0);editor._pulso_ui_mouse(x,283,1,0,0);
 assert.equal(auditions.length,count+1);assert.equal(auditions.at(-1)[0],hand);assert.equal(auditions.at(-1)[3],hand?73:81);
 assert.equal(writes.length,bankWrites);action(31,0);
}
action(20,-1);editor._pulso_ui_destroy();
console.log('Native hand names/codes, preset/automation refresh, fixed count and motion toggle and native draft-scene adapter parity passed');
