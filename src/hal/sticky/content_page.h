// The Sticky's content page: notes, to-do lists, photos and books. Talks to /api/* in net.cpp.
// Photos are converted in the browser to 480 x 800 black and white with an e-ink-safe halftone:
// 4 x 4 cells holding a corner 2 x 2 dot or a full cell: never single pixels or 1 px gaps.
#pragma once
#if defined(ARDUINO)
#include <pgmspace.h>

static const char kContentPage[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>RelaxOS · notes, lists, photos, books</title>
<style>
body{font:17px/1.4 system-ui,-apple-system,sans-serif;margin:0;background:#fff;color:#111}
main{max-width:560px;margin:0 auto;padding:20px}
h1{font-size:28px;margin:8px 0 4px}a{color:#111}
nav{margin:0 0 18px}nav a{margin-right:14px;font-weight:600}
section{border:2px solid #111;border-radius:14px;margin:0 0 20px;padding:12px 16px 16px}
h2{font-size:20px;margin:4px 0 10px}
.card{border-top:2px solid #111;padding:10px 0}
input,textarea{width:100%;box-sizing:border-box;font:inherit;padding:8px 10px;border:2px solid #111;border-radius:10px;margin:4px 0}
textarea{min-height:90px}
.row{display:flex;gap:8px;align-items:center}.row input[type=text]{flex:1}
input[type=checkbox]{width:24px;height:24px;margin:0}
button{font:inherit;font-weight:700;padding:8px 14px;border:2px solid #111;border-radius:10px;background:#fff;color:#111}
button.primary{background:#111;color:#fff}button.small{padding:4px 10px}
.bar{display:flex;gap:8px;flex-wrap:wrap;margin-top:10px}
.photos{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
.photos figure{margin:0}.photos canvas,.photos .scene{width:100%;aspect-ratio:3/5;border:2px solid #111;border-radius:8px;background:#fff;display:block}
.photos .scene{display:flex;align-items:center;justify-content:center;font-size:14px}
.msg{font-weight:600;min-height:1.4em}
#preview{width:240px;height:400px;border:2px solid #111;border-radius:8px;image-rendering:pixelated}
</style></head><body><main>
<h1>RelaxOS</h1>
<nav><a href="/">Settings</a><a href="/wall">Wall</a><a href="#notes">Notes</a><a href="#lists">To-do</a><a href="#photos">Photos</a><a href="#books">Books</a></nav>
<p class="msg" id="msg"></p>

<section id="notes"><h2>Notes</h2><div id="noteList"></div>
<div class="bar"><button onclick="addNote()">Add a note</button><button class="primary" onclick="save('notes')">Save notes</button></div></section>

<section id="lists"><h2>To-do lists</h2><div id="listList"></div>
<div class="bar"><button onclick="addList()">Add a list</button><button class="primary" onclick="save('lists')">Save lists</button></div></section>

<section id="photos"><h2>Photos</h2><div class="photos" id="photoList"></div>
<div class="bar"><button class="primary" onclick="save('photos')">Save photo list</button></div>
<h2 style="margin-top:18px">Add a photo</h2>
<input type="file" id="file" accept="image/*">
<input type="text" id="photoName" placeholder="Name (optional)">
<canvas id="preview" width="480" height="800" hidden></canvas>
<div class="bar"><button class="primary" id="upload" onclick="upload()" disabled>Upload to the Sticky</button></div>
</section>

<section id="books"><h2>Books</h2><p id="bookFree"></p><div id="bookList"></div>
<h2 style="margin-top:18px">Add a book</h2>
<p>EPUB files without copy protection, for example from Project Gutenberg or Standard Ebooks.</p>
<input type="file" id="bookFile" accept=".epub,.rlx,application/epub+zip">
<div class="bar"><button class="primary" onclick="addBook()">Upload to the Sticky</button></div>
</section>
</main>
<script>
let data={notes:[],lists:[],photos:[]},bits=null;
const $=id=>document.getElementById(id), esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
function msg(t){$('msg').textContent=t}
async function load(){data=await (await fetch('/api/data')).json();render()}
function render(){
 $('noteList').innerHTML=data.notes.map((n,i)=>`<div class="card"><div class="row"><input type="text" value="${esc(n.title)}" placeholder="Title" oninput="data.notes[${i}].title=this.value"><input type="text" style="max-width:120px" value="${esc(n.from)}" placeholder="From" oninput="data.notes[${i}].from=this.value"></div><textarea oninput="data.notes[${i}].body=this.value">${esc(n.body)}</textarea><div class="bar"><button class="small" onclick="move('notes',${i},-1)">Up</button><button class="small" onclick="move('notes',${i},1)">Down</button><button class="small" onclick="del('notes',${i})">Delete</button></div></div>`).join('')||'<p>No notes.</p>';
 $('listList').innerHTML=data.lists.map((l,i)=>`<div class="card"><input type="text" value="${esc(l.name)}" placeholder="List name" oninput="data.lists[${i}].name=this.value">${l.items.map((it,j)=>`<div class="row"><input type="checkbox" ${it.done?'checked':''} onchange="data.lists[${i}].items[${j}].done=this.checked"><input type="text" value="${esc(it.text)}" oninput="data.lists[${i}].items[${j}].text=this.value"><button class="small" onclick="data.lists[${i}].items.splice(${j},1);render()">×</button></div>`).join('')}<div class="bar"><button class="small" onclick="addItem(${i})">Add item</button><button class="small" onclick="del('lists',${i})">Delete list</button></div></div>`).join('')||'<p>No lists.</p>';
 $('photoList').innerHTML=data.photos.map((p,i)=>`<figure>${p.scene>=0?`<div class="scene">${esc(p.name)}<br>(built in)</div>`:`<div class="scene">${esc(p.name)}</div>`}<input type="text" value="${esc(p.name)}" oninput="data.photos[${i}].name=this.value"><div class="bar"><button class="small" onclick="move('photos',${i},-1)">←</button><button class="small" onclick="del('photos',${i})">Delete</button></div></figure>`).join('')||'<p>No photos.</p>';
}
function stamp(){const d=new Date();return d.getDate()+' '+d.toLocaleString('en',{month:'short'})+' '+String(d.getHours()).padStart(2,'0')+':'+String(d.getMinutes()).padStart(2,'0')}
function addNote(){if(data.notes.length>=12)return msg('12 notes at most.');data.notes.unshift({title:'New note',from:'',when:stamp(),body:'',voice:0});render()}
function addList(){if(data.lists.length>=8)return msg('8 lists at most.');data.lists.push({name:'New list',items:[]});render()}
function addItem(i){if(data.lists[i].items.length>=10)return msg('10 items per list at most.');data.lists[i].items.push({text:'',done:false});render()}
function del(k,i){data[k].splice(i,1);render()}
function move(k,i,d){const j=i+d;if(j<0||j>=data[k].length)return;[data[k][i],data[k][j]]=[data[k][j],data[k][i]];render()}
async function save(k){
 msg('Saving…');
 const r=await fetch('/api/'+k,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data[k])});
 msg(r.ok?'Saved. The Sticky shows it on its next refresh.':'Could not save ('+r.status+').');
 if(r.ok)load();
}
// Photo: cover-crop to 480x800, stretch contrast, then error diffusion on a grid of 4x4 cells with
// three outputs: white, a 2x2 dot in the cell corner (25% black), a full cell. No single pixels and
// no 1 px gaps (a corner dot keeps 2 px from a black neighbour cell).
$('file').onchange=async e=>{
 const f=e.target.files[0];if(!f)return;
 if(!$('photoName').value)$('photoName').value=f.name.replace(/\.[^.]+$/,'').slice(0,30);
 const img=await createImageBitmap(f),W=480,H=800,c=document.createElement('canvas');c.width=W;c.height=H;
 const g=c.getContext('2d'),s=Math.max(W/img.width,H/img.height);
 g.fillStyle='#fff';g.fillRect(0,0,W,H);
 g.drawImage(img,(W-img.width*s)/2,(H-img.height*s)/2,img.width*s,img.height*s);
 const px=g.getImageData(0,0,W,H).data,CW=W/4,CH=H/4,cell=new Float32Array(CW*CH);
 for(let cy=0;cy<CH;cy++)for(let cx=0;cx<CW;cx++){let sum=0;for(let y=0;y<4;y++)for(let x=0;x<4;x++){const i=((cy*4+y)*W+cx*4+x)*4;sum+=0.299*px[i]+0.587*px[i+1]+0.114*px[i+2]}cell[cy*CW+cx]=1-sum/16/255}
 const sorted=Array.from(cell).sort((a,b)=>a-b),lo=sorted[Math.floor(sorted.length*.02)],hi=sorted[Math.floor(sorted.length*.98)]||1;
 for(let i=0;i<cell.length;i++)cell[i]=Math.min(1,Math.max(0,(cell[i]-lo)/((hi-lo)||1)));
 const out=new Uint8Array(CW*CH),lv=[0,.25,1];
 for(let y=0;y<CH;y++)for(let x=0;x<CW;x++){const i=y*CW+x,v=cell[i];let k=0;for(let q=1;q<3;q++)if(Math.abs(lv[q]-v)<Math.abs(lv[k]-v))k=q;out[i]=k;const e=v-lv[k];
  if(x+1<CW)cell[i+1]+=e*7/16;if(y+1<CH){if(x>0)cell[i+CW-1]+=e*3/16;cell[i+CW]+=e*5/16;if(x+1<CW)cell[i+CW+1]+=e/16}}
 bits=new Uint8Array(W/8*H);const pv=$('preview'),pg=pv.getContext('2d'),im=pg.createImageData(W,H);
 for(let y=0;y<H;y++)for(let x=0;x<W;x++){const k=out[(y>>2)*CW+(x>>2)],lx=x&3,ly=y&3,blk=k==2||(k==1&&lx<=1&&ly<=1);
  if(blk)bits[y*60+(x>>3)]|=0x80>>(x&7);const j=(y*W+x)*4,v=blk?0:255;im.data[j]=im.data[j+1]=im.data[j+2]=v;im.data[j+3]=255}
 pg.putImageData(im,0,0);pv.hidden=false;$('upload').disabled=false;msg('This is how it will look on the Sticky.');
};
async function upload(){
 if(!bits)return;msg('Uploading…');
 const fd=new FormData();fd.append('file',new Blob([bits]),'photo.bin');
 const r=await fetch('/api/photo?name='+encodeURIComponent($('photoName').value||'Photo'),{method:'POST',body:fd});
 msg(r.ok?'Uploaded. It is in Photos on the Sticky.':'Upload failed ('+r.status+'): '+await r.text());
 if(r.ok){bits=null;$('upload').disabled=true;$('preview').hidden=true;$('file').value='';$('photoName').value='';load()}
}
async function loadBooks(){
 const b=await (await fetch('/api/books')).json();
 $('bookFree').textContent=b.card?'Books are on the memory card: '+Math.round(b.free/1048576)+' MB free.':Math.round(b.free/1024)+' KB free on the Sticky (shared with photos). Put a memory card in for more books.';
 $('bookList').innerHTML=b.books.map(k=>`<div class="card row"><span style="flex:1">${esc(k.name.replace(/\.(epub|rlx)$/,'').replace(/_/g,' '))} · ${Math.round(k.size/1024)} KB</span><button class="small" onclick="delBook('${encodeURIComponent(k.name)}')">Delete</button></div>`).join('')||'<p>No books yet.</p>';
}
async function addBook(){
 const f=$('bookFile').files[0];if(!f)return msg('Pick an .epub or .rlx file first.');
 msg('Uploading '+f.name+'…');
 const fd=new FormData();fd.append('file',f,f.name);
 const r=await fetch('/api/book',{method:'POST',body:fd});
 msg(r.ok?'Uploaded. It is in Reader on the Sticky.':'Upload failed ('+r.status+'): '+await r.text());
 if(r.ok)$('bookFile').value='';loadBooks();
}
async function delBook(n){
 if(!confirm('Delete '+decodeURIComponent(n)+' from the Sticky?'))return;
 const r=await fetch('/api/book/delete?name='+n,{method:'POST'});
 msg(r.ok?'Deleted.':'Delete failed ('+r.status+').');loadBooks();
}
load();loadBooks();
</script></body></html>)HTML";
#endif
