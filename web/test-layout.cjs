// SPDX-License-Identifier: MIT
// Exercise the real native and HTML editors, Wasm DSP and browser audio.
const {chromium}=require('playwright');
const http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{
 const file=path.resolve(root,'.'+decodeURIComponent(req.url.split('?')[0]));
 if(!file.startsWith(root+path.sep)){res.writeHead(403).end();return;}
 fs.readFile(file,(error,bytes)=>{if(error){res.writeHead(404).end();return;}
 res.setHeader('Content-Type',file.endsWith('.css')?'text/css':file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':file.endsWith('.html')?'text/html':'application/json');res.end(bytes);});
});
(async()=>{
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
 let page;const errors=[];
 try{
  page=await browser.newPage({viewport:{width:1280,height:1100}});
  page.on('pageerror',error=>errors.push(error.stack||error.message));
  await page.addInitScript(({webgl1})=>{
   if(webgl1){const get=HTMLCanvasElement.prototype.getContext;HTMLCanvasElement.prototype.getContext=function(type,...args){return type==='webgl2'?null:get.call(this,type,...args);};}
   window.sceneVisibility=[];window.scenePointers=[];
   const Observer=IntersectionObserver;
   window.IntersectionObserver=class extends Observer{constructor(callback,options){super((entries,observer)=>{for(const entry of entries)window.sceneVisibility.push({time:performance.now(),tag:entry.target.tagName,class:entry.target.className,visible:entry.isIntersecting,ratio:entry.intersectionRatio,rect:entry.boundingClientRect.toJSON()});callback(entries,observer);},options);}};
   document.addEventListener('pointerdown',e=>{if(e.target.closest?.('.stage-canvas')){window.scenePointers.push({x:e.clientX,y:e.clientY,target:e.target.tagName});window.scenePointers=window.scenePointers.slice(-5);}},{capture:true});
   window.audioProbe={peak:0,frames:0,finite:true,script:0,worklet:0};
   const original=AudioContext.prototype.createScriptProcessor;
   AudioContext.prototype.createScriptProcessor=function(...args){window.audioProbe.script++;return original.apply(this,args);};
   const Node=AudioWorkletNode;
   window.AudioWorkletNode=class extends Node{constructor(...args){super(...args);window.testNode=this;window.audioProbe.worklet++;const meter=args[0].createAnalyser();this.connect(meter);const samples=new Float32Array(meter.fftSize);setInterval(()=>{meter.getFloatTimeDomainData(samples);window.audioProbe.frames+=samples.length;for(const value of samples){window.audioProbe.finite&&=Number.isFinite(value);window.audioProbe.peak=Math.max(window.audioProbe.peak,Math.abs(value));}},10);}};
  },{webgl1:!!process.env.WEBGL1});
  await page.goto(`http://127.0.0.1:${server.address().port}/index.html`);
  await page.locator('#start').click();
  await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});

  await page.selectOption('#view','html');
  await page.locator('.knob input').first().waitFor();
  const tab=name=>page.locator('.instrument-tabs').getByRole('button',{name,exact:true});
  const shots=process.env.SCREENSHOT_DIR;if(shots)fs.mkdirSync(shots,{recursive:true});
  const shot=async name=>{if(shots)await page.screenshot({path:path.join(shots,`Semilla-${name}.png`),fullPage:true});};
  const hands=page.locator('.slot-strip .slot-card[data-slot]'),preset=page.getByLabel('Hand preset',{exact:true});
  assert.equal(await hands.count(),2);
  assert.match(await hands.nth(0).textContent(),/MAR LG/);assert.match(await hands.nth(1).textContent(),/MAR MD/);
  assert.match(await hands.nth(0).getAttribute('aria-label'),/Maraca Large/);
  assert.equal(await page.locator('.add-drum').isVisible(),false);assert.equal(await page.locator('.remove-drum').isVisible(),false);
  assert.equal(await page.getByRole('button',{name:'Hands',exact:true}).isVisible(),false);
  const vibration=page.getByRole('button',{name:'Vibration',exact:true});assert.equal(await vibration.getAttribute('aria-pressed'),'true');
  await vibration.click();assert.equal(await vibration.getAttribute('aria-pressed'),'false');await vibration.click();assert.equal(await vibration.getAttribute('aria-pressed'),'true');
  await preset.selectOption('0');await page.waitForFunction(()=>document.querySelector('.slot-strip button').textContent.includes('CAB MI'));
  await hands.nth(1).click();await preset.selectOption('15');await page.waitForFunction(()=>document.querySelectorAll('.slot-strip button')[1].textContent.includes('ST GR'));
  assert.match(await hands.nth(0).textContent(),/CAB MI/);assert.match(await hands.nth(1).getAttribute('aria-label'),/Studio Grain/);
  await preset.selectOption('10');await hands.nth(0).click();await preset.selectOption('9');
  await shot('desktop');
  await tab('Studio').click();await page.getByRole('tab',{name:'Bodies',exact:true}).waitFor();
  await tab('Inspect').click();await page.waitForFunction(()=>document.querySelectorAll('.mode-lines path').length>0);
  const spectrum=page.getByRole('button',{name:'Spectrum',exact:true});if(await spectrum.getAttribute('aria-pressed')!=='true')await spectrum.click();
  await page.evaluate(()=>window.testNode.scheduleEvents({type:'wam-midi',data:{bytes:[144,36,120]}}));
  await page.waitForFunction(()=>Number(document.querySelector('.studio-spectrum').dataset.level)>0);
  await tab('Microphones').click();assert(await page.getByRole('tab',{name:'Mics',exact:true}).isVisible());
  await page.getByRole('tab',{name:'Compare',exact:true}).click();assert(await page.getByRole('button',{name:'Save recording preset',exact:true}).isVisible());
  await tab('Library').click();assert(await page.getByRole('button',{name:'Rawhide',exact:true}).isVisible());
  await tab('MIDI').click();assert(await page.getByRole('tab',{name:'MIDI',exact:true}).isVisible());
  await tab('All').click();
  const search=page.getByRole('searchbox');await search.fill('Body');assert(await page.locator('.knobs .knob').count()>0);await search.press('Escape');
  await search.fill('pitch');await page.locator('.search-scope').click();assert.equal(await page.locator('.knob-slot').count(),2);await search.fill('shell');assert.equal(await page.locator('.knob-slot').count(),2);assert.equal(await page.locator('.choice-value').count(),2);await page.locator('.search-scope').click();assert.equal(await page.locator('.knobs .knob').count(),1);await page.locator('.clear-search').click();
  const dialog=page.locator('.execution-editor'),field=name=>dialog.getByRole('spinbutton',{name:name+' value',exact:true});
  const open=async note=>{await page.locator(`.piano button[data-midi="${note}"]`).click({modifiers:['Control']});await dialog.waitFor({state:'visible'});};
  const change=async(name,value)=>{await field(name).fill(String(value));await field(name).press('Enter');};
  const saved=()=>page.evaluate(async()=>{const m=await window.testNode.editorRequest('presentation'),v=await window.testNode.getParameterValues(false);return Object.fromEntries(Object.entries(v).filter(([id])=>m[id]?.symbol.startsWith('motion_')&&!m[id].readOnly));});
  const before=await saved();await open(36);assert.equal(await field('Travel').inputValue(),'50');assert.equal(await dialog.locator('.velocity-source').inputValue(),'0');
  await change('Travel',81);await dialog.locator('.part').selectOption('1');assert.equal(await field('Travel').inputValue(),'81');await dialog.locator('.part').selectOption('0');
  assert.deepEqual(await saved(),before);await page.evaluate(()=>window.audioProbe.peak=0);await dialog.locator('.audition').click();await page.waitForFunction(()=>window.audioProbe.peak>1e-6);assert.deepEqual(await saved(),before);
  // The native depth guide auditions this draft, including a changed hand,
  // without adding a fictional hit-position map to continuous shaker motion.
  const live=async symbol=>page.evaluate(async symbol=>{const m=await window.testNode.editorRequest('presentation'),v=await window.testNode.editorRequest('snapshot'),id=Object.keys(m).find(id=>m[id].symbol===symbol);return Number(v[id]);},symbol);
  const humanize=await page.evaluate(async()=>{const m=await window.testNode.editorRequest('presentation'),values=await window.testNode.getParameterValues(false),id=Object.keys(m).find(id=>m[id].symbol==='pulso_model_humanize');const previous=values[id];await window.testNode.setParameterValues({[id]:{id,value:0,normalized:false}});return previous;});
  await page.evaluate(()=>{window.sceneAuditions=[];const request=window.testNode.editorRequest.bind(window.testNode);window.testNode.editorRequest=(kind,data)=>{if(kind==='state'&&data?.key==='executionPreview')window.sceneAuditions.push(data.value.split(' ').map(Number));return request(kind,data);};});
  const scenePoint=async(x,y)=>{const r=await page.locator('.stage-canvas canvas').boundingBox();return{x:r.x+(x-28)/604*r.width,y:r.y+(y-166)/240*r.height};};
  for(const hand of [0,1]){
   await dialog.locator('.part').selectOption(String(hand));await change('Travel',hand?73:81);
   assert.equal(await dialog.locator('.surface-physical').isVisible(),false);assert.equal(await dialog.locator('.surface-selectors [data-surface]').count(),0);
   await dialog.getByRole('button',{name:'Play on 3D instrument',exact:true}).click();await dialog.waitFor({state:'hidden'});
   // A visible resized stage must continue drawing before its native guide can
   // be used. This catches stale offscreen observations in a batched callback.
   await page.waitForFunction(()=>{const c=document.querySelector('.stage-canvas canvas'),width=Math.round(c.clientWidth*Math.min(devicePixelRatio,1.5));return c.width===width&&c.height===Math.round(width*240/604);},null,{timeout:5000});
   const hit=hand?'b_hit':'a_hit',trace=hand?'b_path':'a_path',beforeHit=await live(hit),preferred=await scenePoint(hand?444:216,283);
   const clip=await page.locator('.stage-canvas').evaluate(e=>{const r=e.getBoundingClientRect();return{left:Math.max(0,r.left),top:Math.max(0,r.top),right:Math.min(innerWidth,r.right),bottom:Math.min(innerHeight,r.bottom)};});
   const inside=p=>p.x>clip.left+2&&p.x<clip.right-2&&p.y>clip.top+2&&p.y<clip.bottom-2;
   const preferredInside=inside(preferred),probes=preferredInside?[preferred]:[];
   for(const v of [.25,.35,.45,.55,.65,.75])for(const u of [.2,.3,.4,.5,.6,.7,.8])probes.push({x:clip.left+(clip.right-clip.left)*u,y:clip.top+(clip.bottom-clip.top)*v});
   const auditionCount=await page.evaluate(()=>{window.audioProbe.peak=0;return window.sceneAuditions.length;});let point,attempts=0;
   for(const candidate of probes){
    attempts++;await page.mouse.click(candidate.x,candidate.y);
    try{await page.waitForFunction(count=>window.sceneAuditions.length>count,auditionCount,{timeout:120});point=candidate;break;}catch(error){if(error.name!=='TimeoutError')throw error;}
   }
   console.log('Semilla scene pick:',JSON.stringify({hand,preferredInside,attempts,preferred,point,clip}));
   assert(point,'A visible region of the assigned shaker must audition the current draft');
   await page.waitForFunction(async({symbol,before})=>{const m=await window.testNode.editorRequest('presentation'),v=await window.testNode.editorRequest('snapshot'),id=Object.keys(m).find(id=>m[id].symbol===symbol);return Number.isFinite(v[id])&&Number(v[id])!==before;},{symbol:hit,before:beforeHit});
   const played=await page.evaluate(()=>window.sceneAuditions.at(-1));assert.equal(played[0],hand);assert.equal(played[3],hand?73:81,'Native callback sends the current draft travel');
   const travel=((((await live(trace))-1)>>7)&127)*100/127;assert(Math.abs(travel-(hand?73:81))<1,'DSP motion trace matches the current draft travel');
   await page.waitForFunction(()=>window.audioProbe.peak>1e-6);assert.deepEqual(await saved(),before);
   // Camera gestures go through the native handler and never play another note.
   const hitSerial=await live(hit);await page.mouse.move(point.x,point.y);await page.mouse.down({button:'middle'});await page.mouse.move(point.x+20,point.y+12);await page.mouse.up({button:'middle'});
   await page.keyboard.down('Shift');await page.mouse.down({button:'middle'});await page.mouse.move(point.x+30,point.y+20);await page.mouse.up({button:'middle'});await page.keyboard.up('Shift');
   await page.mouse.wheel(0,-100);await page.waitForTimeout(100);assert.equal(await live(hit),hitSerial);assert.deepEqual(await saved(),before);
   await shot('scene-hand-'+hand);await page.getByRole('button',{name:'Reset camera',exact:true}).click();
   await page.getByRole('button',{name:'Return to profile editor',exact:true}).click();await dialog.waitFor({state:'visible'});assert.equal(await field('Travel').inputValue(),hand?'73':'81');
  }
  await page.evaluate(previous=>window.testNode.setParameterValues({[previous.id]:previous}),humanize);
  await dialog.locator('footer .cancel').click();await open(36);assert.equal(await field('Travel').inputValue(),'50');
  await change('Duration',89);await dialog.locator('.save').click();await dialog.waitFor({state:'hidden'});await open(44);assert.equal(await field('Duration').inputValue(),'89');await dialog.locator('footer .cancel').click();
  await open(36);await dialog.locator('.profile-mode').click();await dialog.locator('.name').fill('Short return');await dialog.locator('.layout-mode').click();await dialog.locator('.layout-name').fill('Practice');
  await change('Travel',30);await dialog.locator('.velocity-source').selectOption('1');await change('Velocity',91);assert.equal(await field('Velocity').inputValue(),'91');
  const curve=await dialog.locator('.envelope-line').getAttribute('d');await change('Braking',99);assert.notEqual(await dialog.locator('.envelope-line').getAttribute('d'),curve);assert(!(await dialog.locator('.envelope-line').getAttribute('d')).includes('NaN'));
  assert.equal(await dialog.locator('.execution-preview').isVisible(),false,'Motion does not show an impact surface');
  await dialog.getByRole('checkbox',{name:'Release grip',exact:true}).uncheck();assert(await field('Grip release').isDisabled());
  await shot('execution');await dialog.locator('.save').click();await dialog.waitFor({state:'hidden'});
  await open(36);assert.equal(await dialog.locator('.profile option:checked').textContent(),'Short return');assert.equal(await dialog.locator('.layout option:checked').textContent(),'Practice');assert.equal(await field('Travel').inputValue(),'30');
  const copied=await saved();await dialog.locator('.profile-mode').click();await dialog.locator('.name').fill('Short return');await dialog.locator('.save').click();assert.match(await dialog.locator('.error').textContent(),/already exists/);assert.deepEqual(await saved(),copied);await dialog.locator('footer .cancel').click();
  const recalled=await saved();await page.evaluate(async()=>{const state=await window.testNode.getState();await window.testNode.setState(state);});assert.deepEqual(await saved(),recalled);
  for(const query of ['Travel','Grip','Humanize','Roll rate','Inertia','Left brake','Execution storage']){await search.fill(query);const titles=await page.locator('.knobs .knob-title').allTextContents();assert(!titles.some(t=>t===query||t.startsWith('Execution storage')),query);}
  await search.fill('');
  await page.locator('.camera-settings > summary').click();await page.getByRole('button',{name:'Orbit right',exact:true}).click();await page.getByRole('button',{name:'Zoom in',exact:true}).click();await page.waitForTimeout(300);
  const landscape=await page.evaluate(()=>JSON.parse(localStorage.getItem('semilla-camera-v1')).landscape);assert(landscape&&Number.isFinite(landscape.yaw));
  await open(36);await page.setViewportSize({width:390,height:844});await page.waitForFunction(oldZoom=>{const p=JSON.parse(localStorage.getItem('semilla-camera-v1'))?.portrait;return p?.focus&&p.zoom>oldZoom;},landscape.zoom);assert((await dialog.boundingBox()).width<=390);assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1));await shot('phone');await dialog.locator('footer .cancel').click();
  const button=page.locator('.piano button[data-midi="36"]');await button.scrollIntoViewIfNeeded();const box=await button.boundingBox(),cdp=await page.context().newCDPSession(page);await cdp.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[{x:box.x+box.width/2,y:box.y+box.height*.8}]});await page.waitForTimeout(650);await dialog.waitFor({state:'visible'});await cdp.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});await dialog.locator('footer .cancel').click();assert.equal(await page.locator('.piano .held').count(),0);
  await page.evaluate(()=>window.originalNode=window.testNode);await page.selectOption('#view','native');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');assert(await page.evaluate(()=>window.testNode===window.originalNode));assert.deepEqual(await saved(),recalled);
  await page.setViewportSize({width:1280,height:1100});await shot('native');
  await page.selectOption('#view','html');await page.locator('.knob input').first().waitFor();await page.waitForTimeout(300);
  assert.deepEqual(await page.evaluate(()=>JSON.parse(localStorage.getItem('semilla-camera-v1')).landscape),landscape,'Landscape scene survives portrait and renderer changes');
  const stage=page.locator('.stage-panel');await stage.locator(':scope > summary').click();await page.waitForTimeout(100);assert.equal(await stage.getAttribute('open'),null);
  await page.selectOption('#view','native');await page.waitForFunction(()=>!document.querySelector('#view').disabled);await page.selectOption('#view','html');await page.locator('.knob input').first().waitFor();assert.equal(await page.locator('.stage-panel').getAttribute('open'),null,'Collapsed scene persists');
  assert.equal(await page.locator('.stage-zone').isVisible(),false);await page.getByRole('button',{name:'Expand 3D view',exact:true}).click();
  await page.locator('.stage-zone').waitFor({state:'visible'});assert.notEqual(await stage.getAttribute('open'),null);assert.deepEqual(await saved(),recalled,'Collapse and restoration preserve the execution bank');
  assert.deepEqual(errors,[]);
  console.log('Semilla browser: native panels, shared/copy transactions, audition, motion graph, state recall, phone and touch passed');
 }catch(error){
  if(page){
   const detail=await page.evaluate(()=>{
    const canvas=document.querySelector('.stage-canvas canvas'),clip=canvas?.closest('.stage-canvas');
    const rect=e=>e?.getBoundingClientRect().toJSON();
    const ancestors=[];for(let e=canvas;e;e=e.parentElement)ancestors.push({tag:e.tagName,class:e.className,scrollLeft:e.scrollLeft,scrollTop:e.scrollTop,overflow:getComputedStyle(e).overflow,display:getComputedStyle(e).display,visibility:getComputedStyle(e).visibility,opacity:getComputedStyle(e).opacity});
    return {visibilityState:document.visibilityState,hidden:document.hidden,metrics:document.querySelector('#metrics')?.textContent,frame:{width:canvas?.width,height:canvas?.height,clientWidth:canvas?.clientWidth,clientHeight:canvas?.clientHeight},visibility:window.sceneVisibility?.slice(-12),pointers:window.scenePointers,canvas:rect(canvas),clip:rect(clip),scroll:{x:scrollX,y:scrollY},ancestors,auditions:window.sceneAuditions?.length,audio:window.audioProbe};
   }).catch(()=>null);
   console.error('Semilla browser diagnostics:',JSON.stringify({errors,...detail}));
   if(process.env.SCREENSHOT_DIR)await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,'Semilla-failure.png'),fullPage:true}).catch(()=>{});
  }
  throw error;
 }finally{await browser.close();server.close();}
})().catch(error=>{console.error(error);process.exitCode=1;});
