// The setup app (served at / by the Sticky). Generated from app_page.html by tools/embed_app_page.py.
#pragma once
#if defined(ARDUINO)
#include <pgmspace.h>
static const char kAppPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes"><meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="RelaxOS"><meta name="theme-color" content="#F4F2ED">
<title>RelaxOS</title>
<style>
:root{--ink:#141414;--paper:#F4F2ED;--grey:#5E5B55;--line:#D9D5CC}
*{box-sizing:border-box}
body{margin:0;background:var(--paper);color:var(--ink);font:16px/1.4 Inter,system-ui,-apple-system,"Segoe UI",sans-serif;-webkit-font-smoothing:antialiased}
button,input,select,textarea{font:inherit;color:inherit}
a{color:var(--ink)}
.app{display:flex;min-height:100vh}
.side{display:none}
main{flex:1;min-width:0;max-width:760px;margin:0 auto;padding:18px 20px 110px}
.top{display:flex;justify-content:space-between;align-items:center}
.brand{font-weight:800;font-size:15px;letter-spacing:.2px}
.pill{display:flex;align-items:center;gap:8px;height:30px;padding:0 12px;border:2px solid var(--ink);border-radius:15px;background:#fff;font-size:13px;font-weight:600;white-space:nowrap}
.pill i{width:1px;height:14px;background:var(--ink)}
h1{margin:22px 0 0;font-size:32px;font-weight:800;letter-spacing:-.8px;line-height:1.1}
.sub{margin:6px 0 0;font-size:15px;color:var(--grey)}
.stack{display:flex;flex-direction:column;gap:14px;margin-top:18px}
.card{background:#fff;border:2px solid var(--ink);border-radius:16px;padding:16px}
.cap{font-size:11px;font-weight:700;letter-spacing:1.3px;color:var(--grey);text-transform:uppercase}
.row{display:flex;justify-content:space-between;gap:10px;font-size:14px;padding:3px 0}.row span:first-child{color:var(--grey)}.row b{font-weight:600;text-align:right}
.grid2{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}
.act{display:flex;flex-direction:column;align-items:flex-start;gap:6px;text-align:left;padding:14px;min-height:92px;background:#fff;border:2px solid var(--ink);border-radius:16px;cursor:pointer}
.act b{font-size:15px}.act small{font-size:12px;color:var(--grey)}
.act:active,.btn:active{transform:translateY(1px)}
.btn{display:inline-flex;align-items:center;justify-content:center;gap:8px;min-height:44px;padding:0 18px;border-radius:22px;border:2px solid var(--ink);background:var(--ink);color:#fff;font-weight:600;font-size:15px;cursor:pointer;white-space:nowrap}
.btn.light{background:#fff;color:var(--ink)}.btn.full{width:100%}.btn:disabled{opacity:.45}
.seg{display:flex;padding:4px;border:2px solid var(--ink);border-radius:22px;background:#fff}
.seg button{flex:1;min-height:36px;border:none;border-radius:18px;background:none;font-size:14px;font-weight:500;cursor:pointer}
.seg button[aria-selected=true]{background:var(--ink);color:#fff;font-weight:700}
.bar{height:8px;border:2px solid var(--ink);border-radius:5px;overflow:hidden}.bar div{height:100%;background:var(--ink)}
.thin{height:6px;border-radius:3px;background:var(--line);overflow:hidden}.thin div{height:100%;background:var(--ink)}
.cover{flex:none;width:46px;height:68px;border-radius:5px;background:var(--ink);border:1.5px solid var(--ink);color:#fff;display:flex;align-items:center;justify-content:center;text-align:center;font:700 8px/1.15 Georgia,serif;padding:4px;overflow:hidden;overflow-wrap:anywhere}
.book{display:flex;gap:14px;align-items:center;padding:12px 0;border-top:1px solid var(--line)}
.book .t{font-size:15px;font-weight:700}.book .m{font-size:13px;color:var(--grey);margin-top:2px}
.tag{font:700 10px Inter,sans-serif;letter-spacing:1px;padding:2px 6px;border-radius:8px;background:var(--ink);color:#fff;vertical-align:2px}
.icon{flex:none;width:44px;height:44px;border:none;background:none;border-radius:22px;cursor:pointer;display:flex;align-items:center;justify-content:center}
.drop{border:2px dashed var(--ink);border-radius:16px;padding:18px;display:flex;align-items:center;gap:14px;background:#fff;cursor:pointer}
.drop b{font-size:15px}.drop small{display:block;font-size:13px;color:var(--grey);margin-top:3px}
.walls{display:flex;gap:12px;overflow-x:auto;padding:4px 2px 6px}
.wcard{flex:none;width:112px;display:flex;flex-direction:column;gap:6px;background:none;border:none;padding:0;text-align:left;cursor:pointer}
.wcard span.box{height:150px;border-radius:12px;background:#fff;border:2px solid var(--line);display:flex;align-items:center;justify-content:center;font-weight:700;font-size:13px}
.wcard[aria-pressed=true] span.box{border:3px solid var(--ink)}
.wcard .n{font-size:14px}.wcard[aria-pressed=true] .n{font-weight:700}
.addw{flex:none;width:72px;height:150px;border-radius:12px;border:2px dashed var(--ink);background:none;cursor:pointer;display:flex;align-items:center;justify-content:center}
.chips{display:flex;gap:8px;overflow-x:auto;padding:8px 2px 4px}
.chips button{flex:none;min-height:38px;padding:0 14px;border-radius:19px;border:2px solid var(--ink);background:#fff;font-size:13px;font-weight:500;cursor:pointer}
.chips button[aria-pressed=true]{background:var(--ink);color:#fff;font-weight:700}
.grid{position:relative;margin:0 auto;background:#fff;border:3px solid var(--ink);border-radius:14px;touch-action:none;user-select:none;-webkit-user-select:none}
.grid .cell{position:absolute;border:1.5px dashed var(--line);border-radius:6px}
.grid .wd{position:absolute;box-sizing:border-box;border:2px solid var(--ink);border-radius:8px;background:#fff;padding:5px 6px;cursor:grab;overflow:hidden}
.grid .wd b{display:block;font-size:12px}.grid .wd small{font-size:10px;color:var(--grey)}
.grid .wd.sel{border-width:3px;box-shadow:0 0 0 3px #fff,0 0 0 5px var(--ink);z-index:2}
.grid .wd .rs{position:absolute;right:-1px;bottom:-1px;width:26px;height:26px;display:none;cursor:nwse-resize}
.grid .wd.sel .rs{display:block}.grid .wd .rs::after{content:"";position:absolute;right:3px;bottom:3px;width:13px;height:13px;border-radius:50%;background:var(--ink);border:2px solid #fff}
.grid .wd.bad{opacity:.45}
.sizes{display:grid;grid-template-columns:repeat(7,minmax(0,1fr));gap:6px}
.sizes button{min-height:40px;border-radius:12px;border:2px solid var(--ink);background:#fff;font-size:12px;font-weight:600;cursor:pointer}
.sizes button[aria-pressed=true]{background:var(--ink);color:#fff}
.addgrid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:8px}
.addgrid button{display:flex;flex-direction:column;align-items:center;gap:2px;padding:10px 4px;border-radius:12px;border:2px solid var(--line);background:#fff;font-size:12px;font-weight:600;cursor:pointer;min-height:48px;justify-content:center}
.st{flex:none;display:flex;flex-direction:column;align-items:center;gap:6px;background:none;border:none;padding:0;font-size:12px;cursor:pointer}
.st .th{width:56px;height:84px;padding:5px;border-radius:9px;background:#fff;border:2px solid var(--line);display:flex;flex-direction:column;gap:3px}
.st[aria-pressed=true]{font-weight:700}.st[aria-pressed=true] .th{border:3px solid var(--ink)}
.th .k{background:var(--ink)}.th .o{border:1.5px solid var(--ink);border-radius:3px}
.sw{display:flex;align-items:center;justify-content:space-between;min-height:46px;border-top:1px solid var(--line);font-size:15px}
.sw input{appearance:none;-webkit-appearance:none;width:44px;height:26px;border-radius:13px;border:2px solid var(--ink);margin:0;cursor:pointer;background:radial-gradient(circle at 11px 50%,var(--ink) 7px,#fff 8px)}
.sw input:checked{background:radial-gradient(circle at 29px 50%,#fff 7px,var(--ink) 8px)}
.item{display:flex;align-items:center;gap:12px;min-height:48px;border-top:1px solid var(--line);font-size:16px}
.item input[type=checkbox]{appearance:none;-webkit-appearance:none;flex:none;width:24px;height:24px;border:2.5px solid var(--ink);border-radius:6px;margin:0;background:#fff;cursor:pointer}
.item input[type=checkbox]:checked{background:var(--ink);box-shadow:inset 0 0 0 3px #fff}
.item input[type=text]{flex:1;min-width:0;border:none;background:none;padding:8px 0;outline-offset:4px}
.item.done input[type=text]{text-decoration:line-through;color:var(--grey)}
.field{width:100%;min-height:44px;padding:0 14px;border:2px solid var(--ink);border-radius:22px;background:var(--paper)}
textarea.field{border-radius:14px;padding:10px 14px;min-height:90px;resize:vertical}
select.field{appearance:auto}
.addrow{display:flex;gap:8px;margin-top:12px}
.round{flex:none;width:44px;height:44px;border-radius:22px;border:2px solid var(--ink);background:var(--ink);color:#fff;display:flex;align-items:center;justify-content:center;cursor:pointer}
.link{display:flex;align-items:center;justify-content:space-between;min-height:52px;padding:0 16px;background:#fff;border:2px solid var(--ink);border-radius:16px;font-size:16px;font-weight:600;cursor:pointer;width:100%;text-align:left}
.link small{font-size:13px;font-weight:500;color:var(--grey);display:flex;align-items:center;gap:6px}
.dash{min-height:48px;border:2px dashed var(--ink);border-radius:16px;background:none;font-weight:600;font-size:15px;display:flex;align-items:center;justify-content:center;gap:8px;cursor:pointer;width:100%}
.group h2{margin:0 0 6px 4px;font-size:11px;font-weight:700;letter-spacing:1.3px;color:var(--grey)}
.group .box{background:#fff;border:2px solid var(--ink);border-radius:16px;overflow:hidden}
.set{border-top:1px solid var(--line)}.set:first-child{border-top:none}
.set>button{display:flex;align-items:center;gap:12px;min-height:52px;padding:0 14px;width:100%;background:none;border:none;text-align:left;cursor:pointer}
.set>button .l{flex:1;font-size:15px;font-weight:600}.set>button .v{font-size:14px;color:var(--grey);text-align:right;max-width:55%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.set .ed{padding:0 14px 16px;display:none;flex-direction:column;gap:10px}.set.open .ed{display:flex}
.set label{font-size:13px;font-weight:600}
.hint{font-size:13px;color:var(--grey);margin:0}
.foot{font-size:12px;color:var(--grey);margin:2px 4px 0}
.photos{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}
.ph{background:#fff;border:2px solid var(--ink);border-radius:12px;padding:8px;display:flex;flex-direction:column;gap:6px;font-size:13px}
.ph .p{aspect-ratio:3/5;border-radius:6px;background:var(--line);display:flex;align-items:center;justify-content:center;text-align:center;font-size:12px;color:var(--grey);padding:6px}
nav.tabs{position:fixed;left:0;right:0;bottom:0;height:calc(78px + env(safe-area-inset-bottom));padding:4px 8px calc(12px + env(safe-area-inset-bottom));background:#fff;border-top:2px solid var(--ink);display:flex;z-index:5}
nav.tabs a{flex:1;display:flex;flex-direction:column;align-items:center;gap:4px;text-decoration:none;padding:8px 0 6px;font-size:11px;font-weight:500}
nav.tabs a span{display:flex;align-items:center;justify-content:center;width:52px;height:30px;border-radius:15px}
nav.tabs a[aria-current=page]{font-weight:700}nav.tabs a[aria-current=page] span{background:var(--ink);color:#fff}
.toast{position:fixed;left:50%;bottom:96px;transform:translateX(-50%);background:var(--ink);color:#fff;padding:10px 16px;border-radius:20px;font-size:14px;max-width:90vw;z-index:9;display:none}
.mini{flex:none;width:96px;height:160px;border:3px solid var(--ink);border-radius:10px;background:#fff;padding:7px 6px;display:flex;flex-direction:column;gap:4px}
.hidden{display:none!important}
@media(min-width:900px){
 .side{display:flex;flex-direction:column;gap:4px;width:240px;flex:none;padding:28px 20px;position:sticky;top:0;height:100vh}
 .side .brand{font-size:18px;padding:0 14px 18px}
 .side a{display:flex;align-items:center;gap:12px;min-height:44px;padding:0 14px;border-radius:22px;text-decoration:none;font-size:15px}
 .side a[aria-current=page]{background:var(--ink);color:#fff;font-weight:700}
 nav.tabs{display:none}main{padding:28px 32px 48px;max-width:980px}.top .brand{visibility:hidden}
 h1{font-size:36px}.toast{bottom:32px}
}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
</style></head>
<body>
<div class="app">
<nav class="side" aria-label="Sections"><div class="brand">RelaxOS</div><div id="sideLinks"></div></nav>
<main>
<div class="top"><div class="brand">RelaxOS</div><div class="pill" id="pill" aria-live="polite">…</div></div>

<section id="home">
<h1 id="hello">Hello</h1><p class="sub" id="homeSub">Connecting to your Sticky…</p>
<div class="stack">
 <div class="card"><div style="display:flex;gap:16px;align-items:center">
  <div class="mini" aria-hidden="true"><div style="display:flex;justify-content:flex-end"><span style="width:22px;height:7px;border:1.5px solid var(--ink);border-radius:4px"></span></div><div style="height:34px;border-radius:5px;background:var(--ink)"></div><div style="display:flex;gap:4px"><div style="flex:1;height:30px;border:1.5px solid var(--ink);border-radius:5px"></div><div style="flex:1;display:flex;flex-direction:column;gap:3px"><div style="flex:1;border:1.5px solid var(--ink);border-radius:5px"></div><div style="flex:1;border-radius:5px;background:var(--ink)"></div></div></div><div style="flex:1;display:flex;gap:4px"><div style="flex:2;border:1.5px solid var(--ink);border-radius:5px"></div><div style="flex:1;border:1.5px solid var(--ink);border-radius:5px"></div></div></div>
  <div style="flex:1;min-width:0;display:flex;flex-direction:column;gap:6px"><div class="cap">On the Sticky now</div><div style="font-size:19px;font-weight:700;line-height:1.2" id="nowShowing">…</div>
  <div class="row"><span>Battery</span><b id="batt">…</b></div><div class="row"><span>Last sync</span><b id="sync">…</b></div><div class="row"><span>Wi-Fi</span><b id="wifi">…</b></div></div>
 </div></div>
 <div class="grid2">
  <button class="act" onclick="act('refresh','Refreshing the screen.')"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M20 11a8 8 0 1 0-2.3 5.7"/><path d="M20 4v7h-7"/></svg><b>Refresh screen</b><small>Clear ghosting</small></button>
  <button class="act" onclick="act('sync','Fetching weather and calendar.')"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><rect x="3" y="5" width="18" height="16" rx="2"/><path d="M3 10h18M8 3v4M16 3v4"/></svg><b>Sync now</b><small>Weather, calendar</small></button>
  <button class="act" onclick="act('awake','Wi-Fi stays on for 15 minutes.')"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M2 9a15 15 0 0 1 20 0"/><path d="M5.5 12.5a10 10 0 0 1 13 0"/><path d="M9 16a5 5 0 0 1 6 0"/><circle cx="12" cy="19.5" r=".6"/></svg><b>Keep Wi-Fi on</b><small>For 15 minutes</small></button>
  <button class="act" onclick="sleepNow()"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M20 14.5A8 8 0 1 1 9.5 4a6.5 6.5 0 0 0 10.5 10.5z"/></svg><b>Sleep now</b><small>Wi-Fi turns off</small></button>
 </div>
 <div class="card hidden" id="readingCard" style="padding:14px"><div style="display:flex;gap:14px;align-items:center"><div class="cover" id="rcCover" style="width:48px;height:70px"></div>
  <div style="flex:1;min-width:0"><div class="cap">Reading</div><div style="font-size:16px;font-weight:700;margin-top:4px" id="rcTitle"></div><div style="font-size:13px;color:var(--grey);margin-top:2px" id="rcMeta"></div><div class="bar" style="margin-top:9px"><div id="rcBar" style="width:0"></div></div></div>
  <a href="#library" aria-label="Open the library" class="icon"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" aria-hidden="true"><path d="M9 6l6 6-6 6"/></svg></a></div></div>
</div>
</section>

<section id="wall" class="hidden">
<h1>Wall</h1><p class="sub">Arrange the widgets, then pick a style. Swipe on the Sticky to switch walls.</p>
<div class="stack">
 <div class="walls" id="wallCards"></div>
 <div class="card" id="wallEditor">
  <div style="display:flex;justify-content:space-between;align-items:center;gap:10px"><label style="flex:1;min-width:0"><span class="hidden">Wall name</span><input class="field" id="wName" maxlength="20" style="font-weight:800;font-size:19px;background:#fff;border-color:transparent;padding:0 4px" oninput="W().name=this.value;dirtyWall()"></label><button class="btn" onclick="saveWalls(true)">Show now</button></div>
  <div class="cap" style="margin-top:12px">Style</div>
  <div class="chips" id="styles"></div>
  <label class="sw" style="border-top:none;margin-top:6px">Full screen (no status pill or name)<input type="checkbox" id="wFull" onchange="W().full=this.checked;dirtyWall();renderGrid()"></label>
  <p class="hint" id="fullHint" style="margin:0 2px 4px"></p>
  <p class="hint" style="margin:10px 2px 8px">Drag a widget to move it, its dot to resize it. Tap one to change it.</p>
  <div id="grid" class="grid"></div>
  <div id="selPanel" class="hidden" style="margin-top:14px;border-top:1px solid var(--line);padding-top:12px">
   <div style="display:flex;justify-content:space-between;align-items:center"><b id="selName" style="font-size:17px"></b><button class="btn light" style="min-height:36px" onclick="removeWidget()">Remove</button></div>
   <div id="pickWrap" class="hidden"><label class="cap" for="pick" id="pickCap" style="display:block;margin:12px 0 8px">Shows</label><select class="field" id="pick" onchange="setPick(+this.value)"></select>
   <div id="speedWrap" class="hidden"><label class="cap" for="speed" style="display:block;margin:12px 0 8px">Speed</label><select class="field" id="speed" onchange="W().widgets[sel].speed=+this.value;dirtyWall()"><option value="1">Fast, about one frame a second</option><option value="0">Every 1.5 s</option><option value="2">Every 3 s, longest battery</option></select></div></div>
   <div class="cap" style="margin:12px 0 8px">Size</div><div class="sizes" id="sizes"></div>
  </div>
  <div class="cap" style="margin:16px 0 8px">Add a widget</div><div class="addgrid" id="addList"></div>
  <div class="cap" style="margin:16px 0 8px">Start from a design</div><div class="chips" id="presets" style="flex-wrap:wrap"></div>
  <div style="display:flex;gap:10px;margin-top:16px"><button class="btn light" onclick="delWall()">Delete wall</button><button class="btn" style="flex:1" id="wSave" onclick="saveWalls(false)">Save</button></div>
 </div>
</div>
</section>

<section id="library" class="hidden">
<h1>Library</h1><p class="sub">Books and manga on the Sticky’s card.</p>
<div class="stack">
 <div class="seg" role="tablist" aria-label="Kind"><button role="tab" aria-selected="true" id="tabBooks" onclick="libKind(false)">Books</button><button role="tab" aria-selected="false" id="tabManga" onclick="libKind(true)">Manga</button></div>
 <label class="drop"><svg width="28" height="28" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M12 16V4"/><path d="M7 9l5-5 5 5"/><path d="M4 16v4h16v-4"/></svg><span style="flex:1"><b>Add books or manga</b><small>EPUB books, or manga made with setup-mac.sh manga (.rlx).</small></span><input type="file" id="bookFile" accept=".epub,.rlx,.cbz,.zip,application/epub+zip" multiple class="hidden" onchange="addBooks(this.files)"></label>
 <div id="uploadState" class="hint hidden"></div>
 <div><div id="books"></div><div class="row" style="font-size:13px;padding-top:12px;border-top:1px solid var(--line)"><span id="bookCount"></span><span id="bookFree" style="color:var(--grey)"></span></div></div>
</div>
</section>

<section id="lists" class="hidden">
<h1>Lists</h1><p class="sub">To-dos, notes and photos for the Sticky.</p>
<div class="stack">
 <div class="seg" role="tablist" aria-label="Kind"><button role="tab" aria-selected="true" data-k="todo" onclick="listKind('todo')">To-do</button><button role="tab" aria-selected="false" data-k="notes" onclick="listKind('notes')">Notes</button><button role="tab" aria-selected="false" data-k="photos" onclick="listKind('photos')">Photos</button></div>
 <div id="todoPane" style="display:flex;flex-direction:column;gap:12px"></div>
 <div id="notesPane" class="hidden" style="flex-direction:column;gap:12px"></div>
 <div id="photosPane" class="hidden" style="flex-direction:column;gap:12px">
  <label class="drop"><svg width="28" height="28" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><rect x="3" y="4" width="18" height="16" rx="2"/><circle cx="9" cy="10" r="2"/><path d="M21 17l-5-5-9 8"/></svg><span style="flex:1"><b>Add a photo</b><small>Cropped to the screen and turned into black-and-white dots.</small></span><input type="file" accept="image/*" class="hidden" onchange="pickPhoto(this)"></label>
  <div class="card hidden" id="photoNew"><canvas id="preview" width="480" height="800" style="width:100%;max-width:240px;display:block;margin:0 auto;border-radius:8px;border:2px solid var(--ink)"></canvas>
   <div class="addrow"><input class="field" id="photoName" placeholder="Name" maxlength="30"><button class="btn" onclick="uploadPhoto()">Send</button></div></div>
  <div class="photos" id="photoList"></div>
 </div>
</div>
</section>

<section id="settings" class="hidden">
<h1>Settings</h1>
<div class="stack" style="gap:16px">
 <div class="group"><h2>CONNECTION</h2><div class="box">
  <div class="set"><button onclick="openSet(this)"><span class="l">Wi-Fi</span><span class="v" id="vWifi"></span></button><div class="ed">
   <label for="sNet">Network</label><select class="field" id="sNet"></select>
   <label for="sNetManual">Or type its name</label><input class="field" id="sNetManual" placeholder="Hidden network" autocomplete="off">
   <label for="sPass">Password</label><input class="field" id="sPass" type="password" placeholder="Leave empty to keep the saved one">
   <p class="hint">After saving, the Sticky restarts and joins this network.</p><button class="btn" onclick="saveWifi()">Save Wi-Fi</button></div></div>
  <div class="set"><button onclick="openSet(this)"><span class="l">Sync</span><span class="v">every hour</span></button><div class="ed"><p class="hint">Weather and calendar update every hour (every 2 hours below 15% battery). Wi-Fi is off in between.</p><button class="btn light" onclick="act('sync','Fetching weather and calendar.')">Sync now</button></div></div>
 </div></div>
 <div class="group"><h2>PLACE AND TIME</h2><div class="box">
  <div class="set"><button onclick="openSet(this)"><span class="l">City</span><span class="v" id="vCity"></span></button><div class="ed">
   <label for="sCity">City (for the weather)</label><div style="display:flex;gap:8px"><input class="field" id="sCity"><button class="btn light" onclick="findCity()">Find</button></div>
   <div style="display:flex;gap:8px"><div style="flex:1"><label for="sLat">Latitude</label><input class="field" id="sLat" inputmode="decimal"></div><div style="flex:1"><label for="sLon">Longitude</label><input class="field" id="sLon" inputmode="decimal"></div></div>
   <label for="sTz">Time zone</label><select class="field" id="sTz">
    <option value="Europe/Prague|CET-1CEST,M3.5.0,M10.5.0/3">Central Europe (Prague, Berlin, Paris)</option>
    <option value="Europe/London|GMT0BST,M3.5.0/1,M10.5.0">UK, Ireland, Portugal</option>
    <option value="Europe/Helsinki|EET-2EEST,M3.5.0/3,M10.5.0/4">Eastern Europe (Helsinki, Kyiv)</option>
    <option value="America/New_York|EST5EDT,M3.2.0,M11.1.0">US Eastern</option>
    <option value="America/Chicago|CST6CDT,M3.2.0,M11.1.0">US Central</option>
    <option value="America/Los_Angeles|PST8PDT,M3.2.0,M11.1.0">US Pacific</option>
    <option value="UTC|UTC0">UTC</option></select>
   <button class="btn" onclick="savePlace()">Save</button></div></div>
  <div class="set"><button onclick="openSet(this)"><span class="l">Calendar</span><span class="v" id="vCal"></span></button><div class="ed">
   <label for="sIcs">Calendar link (ICS)</label><input class="field" id="sIcs" placeholder="https://… .ics">
   <p class="hint">Google Calendar: Settings → your calendar → “Secret address in iCal format”.</p><button class="btn" onclick="saveSettings({ics:$('sIcs').value},'Calendar saved.')">Save</button></div></div>
 </div></div>
 <div class="group"><h2>POWER</h2><div class="box">
  <div class="set"><button onclick="openSet(this)"><span class="l">Sleep after</span><span class="v" id="vSleep"></span></button><div class="ed">
   <label for="sSleep">Deep sleep when not used for</label><select class="field" id="sSleep"><option value="1">1 minute</option><option value="3">3 minutes</option><option value="5">5 minutes</option><option value="10">10 minutes</option><option value="30">30 minutes</option><option value="60">1 hour</option><option value="0">Never</option></select>
   <p class="hint">Asleep, the screen keeps its picture. Press any button to wake it.</p><button class="btn" onclick="saveSettings({sleep:+$('sSleep').value},'Saved.')">Save</button></div></div>
  <div class="set"><button onclick="sleepNow()"><span class="l">Sleep now</span><span class="v"></span></button></div>
 </div></div>
 <p class="foot" id="foot"></p>
</div>
</section>
</main>
</div>
<nav class="tabs" aria-label="Sections" id="tabLinks"></nav>
<div class="toast" id="toast" role="status"></div>

<script>
const $=id=>document.getElementById(id),esc=s=>String(s==null?'':s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const ICON={home:'<path d="M3 11l9-7 9 7"/><path d="M5 10v10h14V10"/>',wall:'<rect x="3" y="3" width="18" height="7" rx="2"/><rect x="3" y="13" width="7.5" height="8" rx="2"/><rect x="13.5" y="13" width="7.5" height="8" rx="2"/>',library:'<path d="M3 5c3-1.5 6-1.5 9 0v15c-3-1.5-6-1.5-9 0z"/><path d="M12 5c3-1.5 6-1.5 9 0v15c-3-1.5-6-1.5-9 0"/>',lists:'<path d="M9 6h12M9 12h12M9 18h12"/><path d="M3.5 6l1.2 1.2L7 5M3.5 12l1.2 1.2L7 11M3.5 18l1.2 1.2L7 17"/>',settings:'<circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M4.9 4.9l2.1 2.1M17 17l2.1 2.1M2 12h3M19 12h3M4.9 19.1L7 17M17 7l2.1-2.1"/>'};
const svg=(k,s=20)=>`<svg width="${s}" height="${s}" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${ICON[k]}</svg>`;
const SECTIONS=[['home','Home'],['wall','Wall'],['library','Library'],['lists','Lists'],['settings','Settings']];
$('tabLinks').innerHTML=SECTIONS.map(([k,l])=>`<a href="#${k}" data-s="${k}"><span>${svg(k)}</span>${l}</a>`).join('');
$('sideLinks').innerHTML=SECTIONS.map(([k,l])=>`<a href="#${k}" data-s="${k}">${svg(k)}${l}</a>`).join('');
function toast(t){const e=$('toast');e.textContent=t;e.style.display='block';clearTimeout(toast.t);toast.t=setTimeout(()=>e.style.display='none',3200)}
async function api(path,opt){const r=await fetch(path,opt);if(!r.ok)throw new Error(await r.text()||r.status);const ct=r.headers.get('content-type')||'';return ct.includes('json')?r.json():r.text()}
const post=(path,body)=>api(path,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});

// ---- Navigation
function show(){const s=(location.hash.slice(1)||'home').split('/')[0],k=SECTIONS.some(x=>x[0]==s)?s:'home';
 for(const [id] of SECTIONS)$(id).classList.toggle('hidden',id!=k);
 document.querySelectorAll('[data-s]').forEach(a=>{if(a.dataset.s==k)a.setAttribute('aria-current','page');else a.removeAttribute('aria-current')});
 if(k=='wall')loadWalls();if(k=='library')loadBooks();if(k=='lists')loadContent();if(k=='settings')loadSettings();window.scrollTo(0,0)}
addEventListener('hashchange',show);

// ---- Home
let status={};
async function loadStatus(){
 try{status=await api('/api/status')}catch(e){$('pill').textContent='Not reachable';$('homeSub').textContent='Is the Sticky awake? Tap its status pill to turn Wi-Fi on.';return}
 const pct=status.battery!=null?Math.round(status.battery*100):null;
 $('pill').innerHTML=`<svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" aria-hidden="true"><path d="M2 9a15 15 0 0 1 20 0"/><path d="M5.5 12.5a10 10 0 0 1 13 0"/><path d="M9 16a5 5 0 0 1 6 0"/></svg>${pct!=null?pct+'%':''}<i></i>${esc(status.time||'')}`;
 const h=status.hour??new Date().getHours();$('hello').textContent=h<5?'Good night':h<12?'Good morning':h<18?'Good afternoon':h<22?'Good evening':'Good night';
 $('homeSub').textContent=status.setupNetwork?'Connected to the Sticky’s own setup network.':'Your Sticky is awake at '+location.host+'.';
 $('nowShowing').textContent=status.app=='Wall'&&status.wall?'Wall · '+status.wall:(status.app||'…');
 $('batt').textContent=pct==null?'…':pct+'% · about '+Math.max(1,Math.round(pct/0.4/24))+' days';
 $('sync').textContent=status.lastSync||'not yet';
 $('wifi').textContent=status.awakeMin?'on for '+status.awakeMin+' more min':'on';
 $('foot').textContent=(status.version||'')+' · '+location.host+(status.ip?' · '+status.ip:'');
}
async function act(what,msg){try{await api('/api/do?what='+what,{method:'POST'});toast(msg);setTimeout(loadStatus,1500)}catch(e){toast('Could not reach the Sticky.')}}
function sleepNow(){if(confirm('Put the Sticky to sleep? Wi-Fi turns off and this page stops working until you tap its pill again.'))act('sleep','Going to sleep.')}

// ---- Wall: your arrangement on the 4 x 8 grid, and its style
let walls=null,wcur=0,wDirty=false,sel=-1;
const W=()=>walls.walls[wcur], COLS=4, ROWS=8;
const PRESETS=[
 ['Morning','bento',[['clock',0,0,4,2],['weather',0,2,2,2],['calendar',2,2,2,2],['todo',0,4,2,3],['reader',2,4,2,2],['battery',2,6,1,1],['drift',3,6,1,1],['notes',0,7,4,1]]],
 ['Poster','poster',[['clock',0,0,4,3],['weather',0,3,4,3],['calendar',0,6,4,2]]],
 ['Newspaper','newspaper',[['clock',0,0,4,2],['weather',0,2,2,3],['calendar',2,2,2,3],['todo',0,5,2,3],['reader',2,5,2,3]]],
 ['Planner','planner',[['calendar',0,0,4,4],['todo',0,4,4,3],['reader',0,7,4,1]]],
 ['Timeline','timeline',[['clock',0,0,4,2],['calendar',0,2,4,3],['weather',0,5,4,2],['notes',0,7,4,1]]],
 ['Dials','dials',[['clock',0,0,4,2],['day',0,2,2,3],['battery',2,2,2,3],['reader',0,5,2,3],['todo',2,5,2,3]]],
 ['Terminal','terminal',[['clock',0,0,4,2],['weather',0,2,4,2],['calendar',0,4,4,2],['todo',0,6,4,2]]],
 ['Gallery','boxes',[['photos',0,0,4,5],['clock',0,5,2,2],['weather',2,5,2,2],['drift',0,7,4,1]]]];
const SIZES=[[1,1],[2,1],[2,2],[4,1],[4,2],[2,4],[4,4]];
const kindLabel=k=>(walls.kinds.find(x=>x.id==k)||{label:k}).label;
// Picture widgets: what they can show (opt 0 = automatic, n = choice n - 1).
const AUTO={photos:'A different photo every hour',games:'Sudoku',reader:'The book you are reading',drift:'Lake',clock:'Digital',weather:'Now'};
const choicesOf=k=>(walls.choices||{})[k];
// The Reader keeps the chosen book by its file, so it stays the same book when the shelf changes.
function setPick(v){const x=W().widgets[sel];x.opt=v;if(x.kind=='reader'){const k=(walls.choices||{}).readerKeys||[];x.pick=v>0&&k[v-1]?k[v-1]:''}dirtyWall();renderGrid()}
function optOf(x){if(x.kind=='reader'&&x.pick){const k=(walls.choices||{}).readerKeys||[];const i=k.indexOf(x.pick);if(i>=0)return i+1}return x.opt||0}
const choiceName=x=>{const c=choicesOf(x.kind),o=optOf(x);return c&&o>0&&c[o-1]?c[o-1]:''};
async function loadWalls(force){if(walls&&!force&&wDirty)return renderWalls();try{walls=await api('/api/walls');wcur=Math.min(walls.current||0,walls.walls.length-1);wDirty=false;sel=-1;renderWalls()}catch(e){toast('Could not load the walls.')}}
function renderWalls(){
 const st=s=>(walls.styles.find(x=>x.id==(s||'boxes'))||walls.styles[0]).label;
 $('wallCards').innerHTML=walls.walls.map((w,i)=>`<button class="wcard" aria-pressed="${i==wcur}" onclick="wcur=${i};sel=-1;renderWalls()"><span class="box">${esc(st(w.style))}</span><span class="n">${esc(w.name)}${i==walls.current?' <span class="tag">NOW</span>':''}</span></button>`).join('')+(walls.walls.length<6?`<button class="addw" aria-label="Add a wall" onclick="addWall()"><svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" aria-hidden="true"><path d="M12 5v14M5 12h14"/></svg></button>`:'');
 const w=W();$('wName').value=w.name;
 $('styles').innerHTML=walls.styles.map(s=>`<button aria-pressed="${s.id==(w.style||'boxes')}" onclick="W().style='${s.id}';dirtyWall();renderWalls()">${esc(s.label)}</button>`).join('');
 $('addList').innerHTML=walls.kinds.map(k=>`<button onclick="addWidget('${k.id}')">${esc(k.label)}</button>`).join('');
 $('presets').innerHTML=PRESETS.map((p,i)=>`<button onclick="usePreset(${i})">${p[0]}</button>`).join('');
 renderGrid();
 $('wSave').textContent=wDirty?'Save':'Saved';$('wSave').disabled=!wDirty;
}
// The grid: the Sticky's 480 x 800 scaled to fit; cells as on the Sticky (wallCell).
let S=0.7;
const full=()=>!!W().full, RH=()=>full()?97:90;
const cellX=c=>(16+c*115)*S, cellY=r=>((full()?16:72)+r*RH())*S;
function renderGrid(){
 const g=$("grid"),wd=Math.min(360,g.parentNode.clientWidth-38);S=wd/480;g.style.width=wd+6+'px';g.style.height=800*S+6+'px';
 let h=full()?'':`<div style="position:absolute;left:${16*S}px;top:${22*S}px;font-weight:800;font-size:13px">${esc(W().name)}</div><div style="position:absolute;right:${16*S}px;top:${20*S}px;width:${112*S}px;height:${34*S}px;border:2px solid var(--ink);border-radius:20px;box-sizing:border-box"></div>`;
 $('wFull').checked=full();$('fullHint').textContent=full()?'Without the pill, tap a Battery widget on the Sticky to turn Wi-Fi on for this app.':'';
 for(let c=0;c<COLS;c++)for(let r=0;r<ROWS;r++)h+=`<span class="cell" style="left:${cellX(c)}px;top:${cellY(r)}px;width:${103*S}px;height:${(RH()-10)*S}px"></span>`;
 W().widgets.forEach((x,i)=>{h+=`<div class="wd${i==sel?' sel':''}" data-i="${i}" style="left:${cellX(x.col)}px;top:${cellY(x.row)}px;width:${(x.w*115-12)*S}px;height:${(x.h*RH()-10)*S}px"><b>${esc(kindLabel(x.kind))}</b><small>${x.w}×${x.h}${choiceName(x)?' · '+esc(choiceName(x)):''}</small><span class="rs" data-rs="1"></span></div>`});
 g.innerHTML=h;
 const x=W().widgets[sel];
 $('selPanel').classList.toggle('hidden',!x);
 $('pickWrap').classList.toggle('hidden',!x||!choicesOf(x.kind));
 $('speedWrap').classList.toggle('hidden',!x||x.kind!='drift');if(x&&x.kind=='drift')$('speed').value=String(x.speed||0);
 if(x&&choicesOf(x.kind)){const c=choicesOf(x.kind),o=optOf(x);$('pickCap').textContent=x.kind=='clock'||x.kind=='weather'?'Look':'Shows';$('pick').innerHTML=`<option value="0">${esc(AUTO[x.kind]||'Automatic')}</option>`+c.map((n,i)=>`<option value="${i+1}"${o==i+1?' selected':''}>${esc(n)}</option>`).join('');if(!o)$('pick').value='0'}
 if(x){$('selName').textContent=kindLabel(x.kind);$('sizes').innerHTML=SIZES.map(([a,b])=>`<button aria-pressed="${x.w==a&&x.h==b}" onclick="setSize(${a},${b})">${a}×${b}</button>`).join('')}
}
function overlaps(i,c,r,w,h){return W().widgets.some((o,j)=>j!=i&&c<o.col+o.w&&o.col<c+w&&r<o.row+o.h&&o.row<r+h)}
function inGrid(c,r,w,h){return c>=0&&r>=0&&w>=1&&h>=1&&c+w<=COLS&&r+h<=ROWS}
function freeSpot(w,h){for(let r=0;r+h<=ROWS;r++)for(let c=0;c+w<=COLS;c++)if(!overlaps(-1,c,r,w,h))return[c,r];return null}
function addWidget(kind){if(W().widgets.length>=16)return toast('16 widgets per wall at most.');const k=walls.kinds.find(x=>x.id==kind)||{w:1,h:1};
 let sz=[k.w||1,k.h||1],spot=freeSpot(...sz);if(!spot){sz=[1,1];spot=freeSpot(1,1)}if(!spot)return toast('The wall is full: remove or shrink a widget first.');
 W().widgets.push({kind,col:spot[0],row:spot[1],w:sz[0],h:sz[1],opt:0});sel=W().widgets.length-1;dirtyWall();renderWalls()}
function setSize(w,h){const x=W().widgets[sel];let c=Math.min(x.col,COLS-w),r=Math.min(x.row,ROWS-h);
 if(overlaps(sel,c,r,w,h)){const s=freeSpotFor(sel,w,h);if(!s)return toast('No room for that size here.');[c,r]=s}
 Object.assign(x,{col:c,row:r,w,h});dirtyWall();renderGrid()}
function freeSpotFor(i,w,h){for(let r=0;r+h<=ROWS;r++)for(let c=0;c+w<=COLS;c++)if(!overlaps(i,c,r,w,h))return[c,r];return null}
function removeWidget(){W().widgets.splice(sel,1);sel=-1;dirtyWall();renderGrid()}
function usePreset(i){const p=PRESETS[i];if(W().widgets.length&&!confirm('Replace this wall’s widgets with the '+p[0]+' design?'))return;
 W().style=p[1];W().widgets=p[2].map(([kind,col,row,w,h])=>({kind,col,row,w,h,opt:0}));sel=-1;dirtyWall();renderWalls()}
// Dragging: move a widget by its body, resize it by the dot. Snaps to cells; refused where it would overlap.
let drag=null;
$('grid').addEventListener('pointerdown',e=>{const el=e.target.closest('.wd');if(!el)return;const i=+el.dataset.i,x=W().widgets[i];
 if(sel!=i){sel=i;renderGrid()}const el2=$('grid').querySelector(`.wd[data-i="${i}"]`);
 drag={i,el:el2,rs:!!e.target.dataset.rs,x0:e.clientX,y0:e.clientY,o:{...x},moved:false};el2.setPointerCapture(e.pointerId);e.preventDefault()});
$('grid').addEventListener('pointermove',e=>{if(!drag)return;const dx=(e.clientX-drag.x0)/S,dy=(e.clientY-drag.y0)/S;if(Math.abs(dx)+Math.abs(dy)>6)drag.moved=true;
 const o=drag.o;let c=o.col,r=o.row,w=o.w,h=o.h;
 if(drag.rs){w=Math.max(1,Math.min(COLS-o.col,o.w+Math.round(dx/115)));h=Math.max(1,Math.min(ROWS-o.row,o.h+Math.round(dy/RH())))}
 else{c=Math.max(0,Math.min(COLS-o.w,o.col+Math.round(dx/115)));r=Math.max(0,Math.min(ROWS-o.h,o.row+Math.round(dy/RH())))}
 drag.to={col:c,row:r,w,h};const bad=overlaps(drag.i,c,r,w,h);
 Object.assign(drag.el.style,{left:cellX(c)+'px',top:cellY(r)+'px',width:(w*115-12)*S+'px',height:(h*RH()-10)*S+'px'});drag.el.classList.toggle('bad',bad);drag.el.querySelector('small').textContent=w+'×'+h});
function endDrag(){if(!drag)return;const d=drag;drag=null;if(d.to&&d.moved&&!overlaps(d.i,d.to.col,d.to.row,d.to.w,d.to.h)&&inGrid(d.to.col,d.to.row,d.to.w,d.to.h)){Object.assign(W().widgets[d.i],d.to);dirtyWall()}else if(d.moved)toast('That spot is taken.');renderGrid()}
$('grid').addEventListener('pointerup',endDrag);$('grid').addEventListener('pointercancel',endDrag);
addEventListener('resize',()=>{if(walls&&!$('wall').classList.contains('hidden'))renderGrid()});
function dirtyWall(){wDirty=true;$('wSave').textContent='Save';$('wSave').disabled=false}
function addWall(){if(walls.walls.length>=6)return;const p=PRESETS[0];walls.walls.push({name:'Wall '+(walls.walls.length+1),style:p[1],widgets:p[2].map(([kind,col,row,w,h])=>({kind,col,row,w,h,opt:0}))});wcur=walls.walls.length-1;sel=-1;dirtyWall();renderWalls()}
function delWall(){if(walls.walls.length<2)return toast('Keep at least one wall.');if(!confirm('Delete the wall “'+W().name+'”?'))return;walls.walls.splice(wcur,1);if(walls.current>=walls.walls.length)walls.current=0;wcur=Math.max(0,wcur-1);sel=-1;dirtyWall();renderWalls()}
async function saveWalls(showIt){try{await post('/api/walls',{current:wcur,walls:walls.walls});walls.current=wcur;wDirty=false;renderWalls();toast(showIt?'The Sticky shows '+W().name+'.':'Saved. The Sticky shows '+W().name+'.')}catch(e){toast('Could not save: '+e.message)}}

// ---- Library
let books=null,manga=false;
function libKind(m){manga=m;$('tabBooks').setAttribute('aria-selected',!m);$('tabManga').setAttribute('aria-selected',m);renderBooks()}
async function loadBooks(){try{books=await api('/api/books');renderBooks()}catch(e){toast('Could not load the books.')}}
function ago(day){if(!books.today||!day)return'new';const d=books.today-day;return d<=0?'today':d==1?'yesterday':d+' days ago'}
function renderBooks(){
 const list=books.books.filter(b=>!!b.manga==manga),nb=books.books.filter(b=>!b.manga).length,nm=books.books.length-nb;
 $('tabBooks').textContent='Books · '+nb;$('tabManga').textContent='Manga · '+nm;
 $('books').innerHTML=list.map(b=>{const t=b.title||b.name.replace(/\.(epub|rlx)$/,'').replace(/_/g,' '),p=b.permille>0?b.permille/10:0;
  return `<div class="book"><div class="cover" data-cover="${esc(b.name)}">${esc(t)}</div><div style="flex:1;min-width:0"><div class="t">${esc(t)}${b.reading?' <span class="tag">READING</span>':''}</div><div class="m">${esc(b.author||(b.manga?'Manga':''))}${b.author||b.manga?' · ':''}${p>=99.5?'finished':b.permille<0?'new':ago(b.lastRead)}</div><div class="thin" style="margin-top:8px"><div style="width:${p}%"></div></div></div><button class="icon" aria-label="Delete ${esc(t)}" onclick="delBook('${encodeURIComponent(b.name)}','${esc(t)}')"><svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M4 7h16M10 11v6M14 11v6M6 7l1 13h10l1-13M9 7V4h6v3"/></svg></button></div>`}).join('')||`<p class="hint" style="padding:12px 0">No ${manga?'manga':'books'} yet.</p>`;
 loadCovers();
 $('bookCount').textContent='On the '+(books.card?'card':'Sticky')+': '+nb+' books, '+nm+' manga';
 $('bookFree').textContent=books.card?(books.free/1073741824).toFixed(1)+' GB free':Math.round(books.free/1024)+' KB free';
}
// Covers: the Reader's black-and-white .cov files ("RCV1", w, h, 1 bit a pixel), drawn into an image.
const covers={};
async function coverURL(name){
 if(name in covers)return covers[name];
 covers[name]=null;
 try{const r=await fetch('/api/cover?name='+encodeURIComponent(name));if(!r.ok)return null;
  const b=new Uint8Array(await r.arrayBuffer());if(String.fromCharCode(...b.slice(0,4))!='RCV1')return null;
  const w=b[4]|b[5]<<8,h=b[6]|b[7]<<8,st=(w+7)>>3,c=document.createElement('canvas');c.width=w;c.height=h;
  const g=c.getContext('2d'),im=g.createImageData(w,h);
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){const v=(b[8+y*st+(x>>3)]&(0x80>>(x&7)))?20:255,j=(y*w+x)*4;im.data[j]=im.data[j+1]=im.data[j+2]=v;im.data[j+3]=255}
  g.putImageData(im,0,0);return covers[name]=c.toDataURL()}catch(e){return null}}
async function loadCovers(){for(const el of document.querySelectorAll('[data-cover]')){const u=await coverURL(el.dataset.cover);if(u){el.style.background='url('+u+') center/cover';el.textContent=''}}}
async function addBooks(files){
 for(const f of files){
  if(/\.(cbz|zip)$/i.test(f.name)){toast('Turn manga into .rlx first: bash setup-mac.sh manga "'+f.name+'"');continue}
  const st=$('uploadState');st.classList.remove('hidden');
  await new Promise(res=>{const x=new XMLHttpRequest(),fd=new FormData();fd.append('file',f,f.name);x.open('POST','/api/book');
   x.upload.onprogress=e=>{st.textContent='Sending '+f.name+'… '+Math.round(e.loaded/e.total*100)+'%'};
   x.onload=()=>{toast(x.status==200?f.name+' is on the Sticky.':'Could not add '+f.name+': '+x.responseText);res()};x.onerror=()=>{toast('Upload failed.');res()};x.send(fd)});
  st.classList.add('hidden');
 }
 $('bookFile').value='';loadBooks();
}
async function delBook(n,t){if(!confirm('Delete “'+t+'” from the Sticky?'))return;try{await api('/api/book/delete?name='+n,{method:'POST'});toast('Deleted.');loadBooks()}catch(e){toast('Could not delete.')}}

// ---- Lists, notes, photos
let content=null,open0=0,saveT={};
async function loadContent(){try{content=await api('/api/data');renderLists();renderNotes();renderPhotos()}catch(e){toast('Could not load the lists.')}}
function listKind(k){document.querySelectorAll('#lists .seg button').forEach(b=>b.setAttribute('aria-selected',b.dataset.k==k));for(const p of['todo','notes','photos'])$(p+'Pane').classList.toggle('hidden',p!=k),$(p+'Pane').style.display=p==k?'flex':''}
function later(kind){clearTimeout(saveT[kind]);saveT[kind]=setTimeout(async()=>{try{await post('/api/'+kind,content[kind])}catch(e){toast('Could not save.')}},700)}
function renderLists(){
 const L=content.lists;
 $('todoPane').innerHTML=L.map((l,i)=>{const left=l.items.filter(x=>!x.done).length;
  if(i!=open0)return `<button class="link" onclick="open0=${i};renderLists()">${esc(l.name)}<small>${left} left <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" aria-hidden="true"><path d="M9 6l6 6-6 6"/></svg></small></button>`;
  return `<div class="card"><div style="display:flex;justify-content:space-between;align-items:center;gap:10px"><input class="field" aria-label="List name" value="${esc(l.name)}" style="font-weight:800;font-size:19px;background:#fff;border-color:transparent;padding:0 4px" oninput="content.lists[${i}].name=this.value;later('lists')"><span style="font-size:13px;color:var(--grey);white-space:nowrap">${left} of ${l.items.length} left</span></div>
  <div style="margin-top:10px">${l.items.map((it,j)=>`<div class="item${it.done?' done':''}"><input type="checkbox" aria-label="Done" ${it.done?'checked':''} onchange="content.lists[${i}].items[${j}].done=this.checked;later('lists');renderLists()"><input type="text" aria-label="Item" value="${esc(it.text)}" oninput="content.lists[${i}].items[${j}].text=this.value;later('lists')"><button class="icon" aria-label="Remove item" onclick="content.lists[${i}].items.splice(${j},1);later('lists');renderLists()"><svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M6 6l12 12M18 6L6 18"/></svg></button></div>`).join('')}</div>
  <form class="addrow" onsubmit="event.preventDefault();addItem(${i},this.t)"><input class="field" name="t" placeholder="Add an item" aria-label="New item" maxlength="40"><button class="round" aria-label="Add item"><svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" aria-hidden="true"><path d="M12 5v14M5 12h14"/></svg></button></form>
  <button class="btn light" style="margin-top:12px" onclick="delList(${i})">Delete list</button></div>`}).join('')+`<button class="dash" onclick="addList()"><svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" aria-hidden="true"><path d="M12 5v14M5 12h14"/></svg>New list</button>`;
}
function addItem(i,inp){const t=inp.value.trim();if(!t)return;if(content.lists[i].items.length>=10)return toast('10 items per list at most.');content.lists[i].items.push({text:t,done:false});later('lists');renderLists();setTimeout(()=>document.querySelector('#todoPane form input').focus(),0)}
function addList(){if(content.lists.length>=8)return toast('8 lists at most.');content.lists.push({name:'New list',items:[]});open0=content.lists.length-1;later('lists');renderLists()}
function delList(i){if(!confirm('Delete the list “'+content.lists[i].name+'”?'))return;content.lists.splice(i,1);open0=0;later('lists');renderLists()}
function stamp(){const d=new Date();return d.getDate()+' '+d.toLocaleString('en',{month:'short'})+' '+String(d.getHours()).padStart(2,'0')+':'+String(d.getMinutes()).padStart(2,'0')}
function renderNotes(){
 $('notesPane').innerHTML=`<button class="dash" onclick="addNote()"><svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" aria-hidden="true"><path d="M12 5v14M5 12h14"/></svg>New note</button>`+content.notes.map((n,i)=>`<div class="card" style="display:flex;flex-direction:column;gap:8px"><div style="display:flex;gap:8px;align-items:center"><input class="field" aria-label="Title" value="${esc(n.title)}" style="font-weight:700;background:#fff" oninput="content.notes[${i}].title=this.value;later('notes')"><button class="icon" aria-label="Delete note" onclick="if(confirm('Delete this note?')){content.notes.splice(${i},1);later('notes');renderNotes()}"><svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M4 7h16M10 11v6M14 11v6M6 7l1 13h10l1-13M9 7V4h6v3"/></svg></button></div><textarea class="field" aria-label="Note" oninput="content.notes[${i}].body=this.value;later('notes')">${esc(n.body)}</textarea><span class="hint">${esc(n.when||'')}${n.from?' · from '+esc(n.from):''}</span></div>`).join('');
}
function addNote(){if(content.notes.length>=12)return toast('12 notes at most.');content.notes.unshift({title:'New note',from:'',when:stamp(),body:'',voice:0});later('notes');renderNotes()}
function renderPhotos(){$('photoList').innerHTML=content.photos.map((p,i)=>`<div class="ph"><div class="p">${esc(p.name)}${p.scene>=0?'<br>(built in)':''}</div><button class="btn light" style="min-height:36px;font-size:13px" onclick="if(confirm('Remove this photo?')){content.photos.splice(${i},1);later('photos');renderPhotos()}">Remove</button></div>`).join('')}
// A photo: cover-crop to 480 x 800, stretch contrast, error diffusion on 4 x 4 cells (white, a 2 x 2 dot, black).
let bits=null;
async function pickPhoto(inp){const f=inp.files[0];if(!f)return;$('photoName').value=f.name.replace(/\.[^.]+$/,'').slice(0,30);
 const img=await createImageBitmap(f),Wd=480,H=800,c=document.createElement('canvas');c.width=Wd;c.height=H;const g=c.getContext('2d'),s=Math.max(Wd/img.width,H/img.height);
 g.fillStyle='#fff';g.fillRect(0,0,Wd,H);g.drawImage(img,(Wd-img.width*s)/2,(H-img.height*s)/2,img.width*s,img.height*s);
 const px=g.getImageData(0,0,Wd,H).data,CW=Wd/4,CH=H/4,cell=new Float32Array(CW*CH);
 for(let cy=0;cy<CH;cy++)for(let cx=0;cx<CW;cx++){let sum=0;for(let y=0;y<4;y++)for(let x=0;x<4;x++){const i=((cy*4+y)*Wd+cx*4+x)*4;sum+=.299*px[i]+.587*px[i+1]+.114*px[i+2]}cell[cy*CW+cx]=1-sum/16/255}
 const so=Array.from(cell).sort((a,b)=>a-b),lo=so[Math.floor(so.length*.02)],hi=so[Math.floor(so.length*.98)]||1;
 for(let i=0;i<cell.length;i++)cell[i]=Math.min(1,Math.max(0,(cell[i]-lo)/((hi-lo)||1)));
 const out=new Uint8Array(CW*CH),lv=[0,.25,1];
 for(let y=0;y<CH;y++)for(let x=0;x<CW;x++){const i=y*CW+x,v=cell[i];let k=0;for(let q=1;q<3;q++)if(Math.abs(lv[q]-v)<Math.abs(lv[k]-v))k=q;out[i]=k;const e=v-lv[k];if(x+1<CW)cell[i+1]+=e*7/16;if(y+1<CH){if(x>0)cell[i+CW-1]+=e*3/16;cell[i+CW]+=e*5/16;if(x+1<CW)cell[i+CW+1]+=e/16}}
 bits=new Uint8Array(Wd/8*H);const pg=$('preview').getContext('2d'),im=pg.createImageData(Wd,H);
 for(let y=0;y<H;y++)for(let x=0;x<Wd;x++){const k=out[(y>>2)*CW+(x>>2)],blk=k==2||(k==1&&(x&3)<=1&&(y&3)<=1);if(blk)bits[y*60+(x>>3)]|=0x80>>(x&7);const j=(y*Wd+x)*4,v=blk?0:255;im.data[j]=im.data[j+1]=im.data[j+2]=v;im.data[j+3]=255}
 pg.putImageData(im,0,0);$('photoNew').classList.remove('hidden');inp.value=''}
async function uploadPhoto(){if(!bits)return;const fd=new FormData();fd.append('file',new Blob([bits]),'photo.bin');
 try{await api('/api/photo?name='+encodeURIComponent($('photoName').value||'Photo'),{method:'POST',body:fd});toast('The photo is in Photos on the Sticky.');bits=null;$('photoNew').classList.add('hidden');loadContent()}catch(e){toast('Could not send: '+e.message)}}

// ---- Settings
let settings=null;
const SLEEP={0:'never',1:'1 min',3:'3 min',5:'5 min',10:'10 min',30:'30 min',60:'1 hour'};
async function loadSettings(){try{settings=await api('/api/settings')}catch(e){return toast('Could not load the settings.')}
 $('vWifi').textContent=settings.ssid||'not set';$('vCity').textContent=settings.city||'not set';$('vCal').textContent=settings.ics?'linked':'not linked';$('vSleep').textContent=SLEEP[settings.sleep]||settings.sleep+' min';
 const nets=settings.networks||[];$('sNet').innerHTML=(settings.ssid?`<option>${esc(settings.ssid)}</option>`:'')+nets.filter(n=>n.ssid!=settings.ssid).map(n=>`<option>${esc(n.ssid)}</option>`).join('')||'<option value="">Searching…</option>';
 $('sCity').value=settings.city||'';$('sLat').value=(+settings.lat).toFixed(4);$('sLon').value=(+settings.lon).toFixed(4);$('sIcs').value=settings.ics||'';$('sSleep').value=settings.sleep;
 for(const o of $('sTz').options)if(o.value.split('|')[0]==settings.tzName)o.selected=true;
 loadStatus()}
function openSet(b){b.parentNode.classList.toggle('open')}
async function saveSettings(obj,msg){try{const r=await post('/api/settings',obj);toast(r.restart?'Saved. The Sticky restarts and joins the network; come back at relaxos.local.':msg);loadSettings()}catch(e){toast('Could not save: '+e.message)}}
function saveWifi(){const ssid=$('sNetManual').value.trim()||$('sNet').value;if(!ssid)return toast('Pick a network.');saveSettings({ssid,password:$('sPass').value},'Saved.')}
function savePlace(){saveSettings({city:$('sCity').value,lat:parseFloat($('sLat').value),lon:parseFloat($('sLon').value),tz:$('sTz').value},'Saved. New weather in a moment.')}
async function findCity(){const q=$('sCity').value.trim();if(!q)return;try{const r=await (await fetch('https://geocoding-api.open-meteo.com/v1/search?count=1&name='+encodeURIComponent(q))).json();const p=r.results&&r.results[0];if(!p)return toast('No place called '+q+'.');$('sCity').value=p.name;$('sLat').value=p.latitude.toFixed(4);$('sLon').value=p.longitude.toFixed(4);toast('Found '+p.name+(p.country?', '+p.country:'')+'.')}catch(e){toast('Could not search: type latitude and longitude instead.')}}

show();loadStatus();loadBooks().then(()=>{const b=books&&books.books.find(x=>x.reading);if(!b)return;const t=b.title||b.name;$('readingCard').classList.remove('hidden');$('rcCover').textContent=t;$('rcCover').dataset.cover=b.name;loadCovers();$('rcTitle').textContent=t;$('rcMeta').textContent=Math.max(0,Math.round(b.permille/10))+'% read · '+ago(b.lastRead);$('rcBar').style.width=Math.max(0,b.permille/10)+'%'});
setInterval(()=>{if(!document.hidden&&(location.hash||'#home')=='#home')loadStatus()},20000);
</script>
</body></html>
)HTML";
#endif
