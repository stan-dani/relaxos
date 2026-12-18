// The Wall editor (design "RelaxOS Wall", 17 Dec): walls as tabs, widgets as simple boxes on the
// Sticky's 4 x 8 grid. Add from the list, drag to move, drag the corner to resize, Save. Talks to
// /api/walls in net.cpp; the Sticky draws the real widgets.
#pragma once
#if defined(ARDUINO)
#include <pgmspace.h>

static const char kWallPage[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>RelaxOS · Wall editor</title>
<style>
body{font:16px/1.4 system-ui,-apple-system,sans-serif;margin:0;background:#f6f6f4;color:#111}
header{display:flex;flex-wrap:wrap;gap:12px;align-items:center;justify-content:space-between;padding:14px 20px;background:#fff;border-bottom:1px solid #ddd}
h1{font-size:22px;margin:0}a{color:#111}
nav{display:flex;gap:8px;flex-wrap:wrap}
button{font:inherit;font-weight:600;padding:8px 14px;border:2px solid #111;border-radius:10px;background:#fff;color:#111;cursor:pointer}
button.on,button.primary{background:#111;color:#fff}button.quiet{border-color:#c8c8c8}
main{display:flex;flex-wrap:wrap;gap:20px;padding:20px;align-items:flex-start;justify-content:center}
aside{flex:1 1 240px;max-width:300px;background:#fff;border:1px solid #ddd;border-radius:14px;padding:16px}
.group{font-size:12px;font-weight:700;letter-spacing:1px;color:#555;margin:14px 0 6px}
.add{display:block;width:100%;text-align:left;margin:6px 0;font-weight:500;border:1.5px solid #c8c8c8}
#stage{position:relative;flex:none}
#screen{position:absolute;left:0;top:0;width:480px;height:800px;background:#fff;border:2px solid #111;border-radius:22px;transform-origin:0 0;overflow:hidden;touch-action:none}
.col{position:absolute;top:72px;width:103px;height:710px;background:#f3f4f6;border-radius:6px}
.title{position:absolute;left:16px;top:24px;font-weight:700;font-size:22px}
.pill{position:absolute;right:16px;top:20px;width:112px;height:34px;box-sizing:border-box;border:2px dashed #9a9a9a;border-radius:17px;font-size:12px;color:#555;display:flex;align-items:center;justify-content:center}
.w{position:absolute;box-sizing:border-box;border:2px dashed #8a8a8a;border-radius:12px;background:#fafafa;padding:8px 10px;cursor:grab;user-select:none;touch-action:none}
.w b{display:block;font-size:15px}.w span{font-size:13px;color:#555}
.w.sel{border:3px solid #111;background:#eee}.w.bad{border-color:#c00;background:#fee}
.grip{position:absolute;right:-8px;bottom:-8px;width:22px;height:22px;background:#fff;border:3px solid #111;border-radius:5px;cursor:nwse-resize;touch-action:none}
label{display:block;font-size:13px;font-weight:600;margin-top:12px}
select,input[type=text]{display:block;width:100%;box-sizing:border-box;margin-top:6px;padding:8px 10px;border:1.5px solid #c8c8c8;border-radius:8px;font:inherit;background:#fff}
.sizes{display:flex;align-items:center;gap:8px;margin-top:6px}.sizes button{padding:4px 12px}
.msg{font-weight:600;min-height:1.4em;text-align:center;width:100%;margin:0}
.hint{font-size:13px;color:#555;text-align:center;margin-top:8px}
@media(max-width:760px){main>section{order:-1}}
</style></head><body>
<header><div style="display:flex;gap:14px;align-items:baseline;flex-wrap:wrap"><h1>Wall editor</h1><a href="/#wall">← Back to setup</a></div>
<nav id="tabs"></nav>
<div style="display:flex;gap:8px"><button onclick="save(true)">Preview on Sticky</button><button class="primary" onclick="save(false)">Save</button></div></header>
<p class="msg" id="msg"></p>
<main>
<aside><div style="font-weight:700">Widgets</div><div style="font-size:13px;color:#555">Tap to add to the wall</div><div id="lib"></div></aside>
<section><div id="stage"><div id="screen"></div></div><div class="hint">Drag a box to move it, its corner to resize. 4 × 8 grid.</div></section>
<aside id="insp"></aside>
</main>
<script>
const $=id=>document.getElementById(id),esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const COLS=4,ROWS=8;let data={walls:[],kinds:[],styles:[],current:0},cur=0,sel=-1,scale=1;
const cell=(c,r,w,h)=>({x:16+c*115,y:72+r*90,w:w*115-12,h:h*90-10});
const kind=id=>data.kinds.find(k=>k.id==id)||{label:id,minW:1,minH:1,w:2,h:2};
const wall=()=>data.walls[cur];
const styleOf=w=>data.styles.find(s=>s.id==(w.style||'boxes'))||{id:'boxes',label:'Boxes',layout:false,parts:[]};
const BLURB={boxes:'Your widgets in outlined boxes, placed where you want.',bento:'Rounded tiles: a black clock tile, weather, battery, next event, to-dos and your book.',newspaper:'A front page: masthead, the time as headline, weather and today as articles.',terminal:'The wall as a command\'s output, white on black.',
 poster:'The time, the temperature and the next event, as big as they go.',planner:'A diary page: the day, its hours with your events, to-dos and a bookmark.',timeline:'The next 15 hours down a line, events on it, the weather beside it.',dials:'Rings for the day, battery, your book and the to-dos.'};
function msg(t){$('msg').textContent=t}
async function load(){
  try{const r=await fetch('/api/walls');data=await r.json();cur=data.current||0;if(location.hash){const h=+location.hash.slice(1);if(h>=0&&h<data.walls.length)cur=h}}catch(e){msg('Could not reach the Sticky.');return}
  if(!data.walls.length)data.walls=[{name:'Wall',style:'boxes',show:127,widgets:[]}];
  data.styles=data.styles||[];
  fitScale();render();
}
function fitScale(){const room=Math.min(480,window.innerWidth-40);scale=room/480;$('screen').style.transform='scale('+scale+')';$('stage').style.width=(480*scale)+'px';$('stage').style.height=(800*scale)+'px'}
window.addEventListener('resize',()=>{fitScale()});
function overlaps(a,ws,skip){return ws.some((b,i)=>i!==skip&&a.col<b.col+b.w&&b.col<a.col+a.w&&a.row<b.row+b.h&&b.row<a.row+a.h)}
function inGrid(a){return a.col>=0&&a.row>=0&&a.col+a.w<=COLS&&a.row+a.h<=ROWS}
function render(){
  $('tabs').innerHTML=data.walls.map((w,i)=>`<button class="${i==cur?'on':''}" onclick="pick(${i})">${esc(w.name)}</button>`).join('')+(data.walls.length<6?'<button class="quiet" onclick="addWall()">+ New wall</button>':'');
  const groups={};data.kinds.forEach(k=>{const g=k.label.split(' · ')[0];(groups[g]=groups[g]||[]).push(k)});
  $('lib').innerHTML=Object.keys(groups).map(g=>`<div class="group">${esc(g.toUpperCase())}</div>`+groups[g].map(k=>`<button class="add" onclick="addWidget('${k.id}')">${esc(k.label.split(' · ')[1]||k.label)}</button>`).join('')).join('');
  const st=styleOf(wall());
  if(st.layout){sel=-1;
    $('lib').innerHTML=`<p style="font-size:14px">${esc(st.label)} has a fixed layout: no boxes to place. Tick what to show on the right.</p>`;
    const on=st.parts.filter(p=>(wall().show??127)&p.bit);
    $('screen').innerHTML=`<div class="pill">status pill</div><div style="position:absolute;left:32px;right:32px;top:150px;text-align:center"><div style="font-size:40px;font-weight:800">${esc(st.label)}</div><p style="font-size:20px;color:#444">${esc(BLURB[st.id]||'')}</p><p style="font-size:18px;margin-top:40px">${on.length?'Showing: '+on.map(p=>esc(p.label)).join(', '):'Nothing ticked yet.'}</p></div>`;
    inspector();return}
  let h='';for(let c=0;c<COLS;c++)h+=`<div class="col" style="left:${16+c*115}px"></div>`;
  h+=`<div class="title">${esc(wall().name)}</div><div class="pill">status pill</div>`;
  wall().widgets.forEach((w,i)=>{const r=cell(w.col,w.row,w.w,w.h),k=kind(w.kind),p=k.label.split(' · ');
    h+=`<div class="w${i==sel?' sel':''}" data-i="${i}" style="left:${r.x}px;top:${r.y}px;width:${r.w}px;height:${r.h}px"><b>${esc(p[0])}</b><span>${esc(p[1]||'')} · ${w.w}×${w.h}</span>${i==sel?'<div class="grip" data-grip="1"></div>':''}</div>`});
  $('screen').innerHTML=h;
  inspector();
}
function inspector(){
  const w=sel>=0?wall().widgets[sel]:null;
  if(!w){const st=styleOf(wall()),show=wall().show??127;
    const opts=g=>data.styles.filter(s=>s.layout==g).map(s=>`<option value="${s.id}"${s.id==st.id?' selected':''}>${esc(s.label)}</option>`).join('');
    $('insp').innerHTML=`<div class="group" style="margin-top:0">THIS WALL</div>
    <label>Name<input type="text" id="wname" value="${esc(wall().name)}" maxlength="20" onchange="wall().name=this.value;render()"></label>
    <label>Style<select onchange="wall().style=this.value;render()"><optgroup label="Arrange it yourself">${opts(false)}</optgroup><optgroup label="Ready-made designs">${opts(true)}</optgroup></select></label>
    <p style="font-size:13px;color:#555">${esc(BLURB[st.id]||'')}</p>
    ${st.layout?'<label>Show</label>'+st.parts.map(p=>`<label style="font-weight:400;display:flex;gap:8px;align-items:center;margin-top:6px"><input type="checkbox"${show&p.bit?' checked':''} onchange="toggle(${p.bit},this.checked)">${esc(p.label)}</label>`).join(''):`<p style="font-size:13px;color:#555">${wall().widgets.length} widgets. Tap a box to change it.</p>`}
    <button class="quiet" style="margin-top:16px" onclick="delWall()" ${data.walls.length<2?'disabled':''}>Delete this wall</button>`;return}
  const k=kind(w.kind),p=k.label.split(' · ');
  const count=(w.kind=='todo'||w.kind=='calendar-next')?`<label>Show<select onchange="wall().widgets[sel].opt=+this.value">${[[0,'As many as fit'],[3,'3'],[5,'5']].map(o=>`<option value="${o[0]}"${w.opt==o[0]?' selected':''}>${o[1]}</option>`).join('')}</select></label>`:'';
  const upd=['It does not change on its own.','It updates every minute while the Sticky sleeps.','It updates every hour while the Sticky sleeps (with Wi-Fi).'][k.update||0];
  $('insp').innerHTML=`<div class="group" style="margin-top:0">SELECTED</div><div style="font-size:22px;font-weight:700">${esc(p[0])}</div>
    <label>Style<select onchange="restyle(this.value)">${data.kinds.filter(x=>x.label.split(' · ')[0]==p[0]).map(x=>`<option value="${x.id}"${x.id==w.kind?' selected':''}>${esc(x.label.split(' · ')[1]||x.label)}</option>`).join('')}</select></label>${count}
    <label>Size</label><div class="sizes">Width <button onclick="grow(-1,0)">−</button><b>${w.w}</b><button onclick="grow(1,0)">+</button></div>
    <div class="sizes">Height <button onclick="grow(0,-1)">−</button><b>${w.h}</b><button onclick="grow(0,1)">+</button></div>
    <p style="font-size:13px;color:#555">${k.app?'Tapping it on the Sticky opens '+esc(k.app)+'. ':''}${upd}</p>
    <button class="quiet" style="width:100%" onclick="removeW()">Remove from wall</button>
    <button class="quiet" style="width:100%;margin-top:8px" onclick="sel=-1;render()">Done</button>`;
}
function pick(i){cur=i;sel=-1;render()}
function toggle(bit,on){const s=wall().show??127;wall().show=on?s|bit:s&~bit;render()}
function addWall(){data.walls.push({name:'Wall '+(data.walls.length+1),style:'boxes',show:127,widgets:[]});cur=data.walls.length-1;sel=-1;render()}
function delWall(){if(data.walls.length<2||!confirm('Delete the wall "'+wall().name+'"?'))return;data.walls.splice(cur,1);cur=Math.max(0,cur-1);sel=-1;render()}
function freeSpot(w,h){for(let r=0;r+h<=ROWS;r++)for(let c=0;c+w<=COLS;c++){const a={col:c,row:r,w,h};if(!overlaps(a,wall().widgets,-1))return a}return null}
function addWidget(id){const k=kind(id);if(wall().widgets.length>=16){msg('A wall holds at most 16 widgets.');return}
  let a=freeSpot(k.w,k.h)||freeSpot(k.minW,k.minH);if(!a){msg('No room left on this wall: remove or shrink something first.');return}
  wall().widgets.push({kind:id,col:a.col,row:a.row,w:a.w,h:a.h,opt:0});sel=wall().widgets.length-1;msg('');render()}
function removeW(){wall().widgets.splice(sel,1);sel=-1;render()}
function restyle(id){const w=wall().widgets[sel],k=kind(id);const a={...w,kind:id,w:Math.max(w.w,k.minW),h:Math.max(w.h,k.minH)};
  if(!inGrid(a)||overlaps(a,wall().widgets,sel)){msg('That style needs more room here.');render();return}Object.assign(w,a);render()}
function grow(dw,dh){const w=wall().widgets[sel],k=kind(w.kind);const a={...w,w:w.w+dw,h:w.h+dh};
  if(a.w<k.minW||a.h<k.minH){msg('That is its smallest size.');return}
  if(!inGrid(a)||overlaps(a,wall().widgets,sel)){msg('No room for that.');return}Object.assign(w,a);msg('');render()}
// Dragging: move a box, or resize it from its corner. Snaps to cells; refuses overlaps.
let drag=null;
$('screen').addEventListener('pointerdown',e=>{const box=e.target.closest('.w');if(!box){sel=-1;render();return}
  const i=+box.dataset.i;if(i!==sel){sel=i;render()}
  const w=wall().widgets[i];drag={i,grip:!!e.target.dataset.grip,x:e.clientX,y:e.clientY,start:{...w},el:$('screen').querySelector(`.w[data-i="${i}"]`)};
  e.preventDefault()});
window.addEventListener('pointermove',e=>{if(!drag)return;const dx=(e.clientX-drag.x)/scale,dy=(e.clientY-drag.y)/scale,s=drag.start,k=kind(s.kind);
  let a={...s};if(drag.grip){a.w=Math.max(k.minW,Math.min(COLS-s.col,s.w+Math.round(dx/115)));a.h=Math.max(k.minH,Math.min(ROWS-s.row,s.h+Math.round(dy/90)))}
  else{a.col=Math.max(0,Math.min(COLS-s.w,s.col+Math.round(dx/115)));a.row=Math.max(0,Math.min(ROWS-s.h,s.row+Math.round(dy/90)))}
  const ok=!overlaps(a,wall().widgets,drag.i);drag.cand=ok?a:null;const r=cell(a.col,a.row,a.w,a.h);
  Object.assign(drag.el.style,{left:r.x+'px',top:r.y+'px',width:r.w+'px',height:r.h+'px'});drag.el.classList.toggle('bad',!ok)});
window.addEventListener('pointerup',()=>{if(!drag)return;if(drag.cand)Object.assign(wall().widgets[drag.i],drag.cand);drag=null;render()});
async function save(preview){
  data.current=cur;msg('Saving…');
  try{const r=await fetch('/api/walls',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({current:cur,walls:data.walls})});
    msg(r.ok?(preview?'Sent: the Sticky shows this wall now.':'Saved. The Sticky shows this wall now.'):'The Sticky did not accept it: '+await r.text())}
  catch(e){msg('Could not reach the Sticky. Is its Wi-Fi still on?')}
}
load();
</script></body></html>)HTML";
#endif
