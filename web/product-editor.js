// SPDX-License-Identifier: MIT
import {mountInstrument} from './instrument-editor.js';
import {mountExecutionEditor} from './execution-editor.js';
import {mountWorkbench} from './instrument-workbench.js';
export default (plugin,root,options)=>mountInstrument(plugin,root,options,{
 product:'Semilla',noun:'hand',plural:'hands',surfaces:[],
 actions:{count:null,hands:null},
 tabs:['All','Play','Body','Mix','Execution','Studio','Player','Microphones','Recording','FX','Room','Outputs','Inspect','Library','MIDI'],
 mountExecution:mountExecutionEditor,mountWorkbench:(root,options)=>mountWorkbench(root,options,{product:'Semilla',pages:['Library','MIDI'],actions:{kit:80,learn:null}}),workPages:['Library','MIDI'],
 studio:{contactText:'Each key owns its motion trajectory, braking, grip, velocity and repetition. Shell, fill, hardness, rebound and friction belong to the instrument.'}
});
