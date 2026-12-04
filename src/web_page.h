// Live view served at http://<ip>/ . Polls /api/state twice a second.
#pragma once
#include <pgmspace.h>

static const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Slotcar Monitor</title>
<style>
:root{--bg:#0f1318;--panel:#1b222b;--text:#f2f4f7;--dim:#8a96a3;--red:#e10600;--best:#c66bff}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
header{display:flex;align-items:baseline;gap:1rem;padding:.8rem 1.2rem;background:var(--panel);border-bottom:3px solid var(--red)}
h1{font-size:1.1rem;margin:0;letter-spacing:.08em}
#track{color:var(--dim)}
#cu{margin-left:auto;font-size:.85rem;color:var(--dim)}
#cu.ok::before{content:"\25CF ";color:#35c26b}
#cu.off::before{content:"\25CF ";color:var(--red)}
#info{display:flex;justify-content:space-between;align-items:center;padding:.6rem 1.2rem;font-variant-numeric:tabular-nums}
#main{font-size:clamp(1.6rem,5vw,3.2rem);font-weight:600}
#clock{font-size:clamp(1.1rem,3vw,2rem);color:var(--dim)}
#lights{display:flex;gap:.5rem}
#lights i{width:1.5rem;height:1.5rem;border-radius:50%;background:#3a1414}
#lights i.on{background:var(--red)}
table{width:100%;border-collapse:collapse;font-size:clamp(1rem,3.2vw,2.2rem);font-variant-numeric:tabular-nums}
th{font-size:.55em;font-weight:400;color:var(--dim);text-align:right;padding:.2rem .8rem}
td{padding:.45rem .8rem;text-align:right;white-space:nowrap}
th:nth-child(2),td:nth-child(2){text-align:left}
td:first-child{text-align:center;font-weight:700;width:2.2em}
tr:nth-child(odd) td{background:var(--panel)}
.chip{display:inline-block;width:.35em;height:1em;border-radius:2px;margin-right:.5em;vertical-align:-.12em}
.best{color:var(--best)}.dim{color:var(--dim)}
.fuel{display:block;height:4px;width:6em;background:#33151a;border-radius:2px;margin-top:3px}
.fuel b{display:block;height:100%;background:#35c26b;border-radius:2px}
footer{padding:.8rem 1.2rem;color:var(--dim);font-size:.9rem;display:flex;justify-content:space-between;gap:1rem;flex-wrap:wrap}
footer a{color:var(--dim)}
#rec{color:var(--best)}
#idle{padding:1.2rem}
#idle div{padding:.5rem 0;border-bottom:1px solid var(--panel);display:flex;justify-content:space-between}
</style></head><body>
<header><h1>SLOTCAR MONITOR</h1><span id="track"></span><span id="cu"></span></header>
<div id="info"><div id="main"></div><div id="lights"></div><div id="clock"></div></div>
<table id="tbl"><thead><tr id="head"></tr></thead><tbody id="rows"></tbody></table>
<div id="idle"></div>
<footer><span id="rec"></span><span><a href="/update">Firmware-Update</a></span></footer>
<script>
const L={de:{driver:"Fahrer",laps:"Rd.",last:"Letzte",best:"Beste",gap:"Abstand",pits:"Box",lap:"Runde",
practice:"Training",finish:"Ziel!",paused:"Pause",ready:"Achtung ...",fs:"Fehlstart!",cuOk:"CU verbunden",
cuOff:"CU nicht verbunden",record:"Streckenrekord",newRecord:"Neuer Streckenrekord",idle:"Kein Rennen aktiv",
result:"Ergebnis",lapUnit:"Rd.",none:"kein Rekord"},
en:{driver:"Driver",laps:"Laps",last:"Last",best:"Best",gap:"Gap",pits:"Pits",lap:"Lap",
practice:"Practice",finish:"Finish!",paused:"Paused",ready:"Get ready ...",fs:"False start!",cuOk:"CU connected",
cuOff:"CU not connected",record:"Track record",newRecord:"New track record",idle:"No race running",
result:"Result",lapUnit:"lap",none:"no record"},
ko:{driver:"드라이버",laps:"랩",last:"최근",best:"최고",gap:"차이",pits:"피트",lap:"랩",
practice:"연습",finish:"피니시!",paused:"일시정지",ready:"준비 ...",fs:"부정 출발!",cuOk:"CU 연결됨",
cuOff:"CU 연결 안 됨",record:"트랙 기록",newRecord:"새 트랙 기록",idle:"진행 중인 레이스 없음",
result:"결과",lapUnit:"랩",none:"기록 없음"}};
const COLORS=["#e53935","#1e88e5","#fdd835","#43a047","#fb8c00","#eceff1"];
const $=id=>document.getElementById(id);
const esc=s=>String(s).replace(/[&<>"]/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]));
function lap(ms){if(!ms)return"-";const m=Math.floor(ms/60000),s=Math.floor(ms/1000)%60,t=String(ms%1000).padStart(3,"0");
return m?m+":"+String(s).padStart(2,"0")+"."+t:s+"."+t}
function clock(ms){const s=Math.floor(ms/1000),m=Math.floor(s/60);return String(m).padStart(2,"0")+":"+String(s%60).padStart(2,"0")}
function render(d){
const t=L[d.lang]||L.de;
$("track").textContent=d.track||"";
$("cu").textContent=d.cu?t.cuOk:t.cuOff;$("cu").className=d.cu?"ok":"off";
const show=d.active&&d.phase!="idle";
$("tbl").style.display=show?"":"none";$("idle").style.display=show?"none":"";
let main="",right=show?clock(d.elapsed):"";
if(!show){main=t.idle}
else if(d.phase=="finished")main=t.result;
else if(d.phase=="finishing")main=t.finish;
else if(d.phase=="falsestart")main=t.fs;
else if(d.phase=="paused")main=t.paused;
else if(d.phase=="arming"||d.phase=="countdown")main=t.ready;
else if(d.mode=="laps")main=t.lap+" "+Math.min(d.leaderLaps+1,d.lapTarget)+"/"+d.lapTarget;
else if(d.mode=="time"){main=clock(Math.max(0,d.timeLimit-d.elapsed)+999);right=t.lap+" "+d.leaderLaps}
else main=t.practice;
$("main").textContent=main;$("clock").textContent=right;
const lights=show&&["arming","countdown","paused","falsestart"].includes(d.phase);
$("lights").innerHTML=lights?[0,1,2,3,4].map(i=>'<i class="'+(i<d.lights?"on":"")+'"></i>').join(""):"";
$("head").innerHTML=["",t.driver,t.laps,t.last,t.best,t.gap].concat(d.fuel?[t.pits]:[]).map(h=>"<th>"+h+"</th>").join("");
$("rows").innerHTML=d.cars.map((c,i)=>{
let gap="";if(i>0&&c.pos){gap=c.gapLaps>0?"+"+c.gapLaps+" "+t.lapUnit:(c.gapMs?"+"+(c.gapMs/1000).toFixed(3):"")}
const fuel=d.fuel?'<span class="fuel"><b style="width:'+Math.round(c.fuel/15*100)+'%"></b></span>':"";
return"<tr><td>"+(c.pos||"-")+'</td><td><span class="chip" style="background:'+COLORS[c.slot-1]+'"></span>'+esc(c.name)+
(c.finished?" &#10003;":"")+fuel+"</td><td>"+c.laps+"</td><td>"+lap(c.last)+'</td><td class="'+(c.slot-1==d.bestCar&&c.best?"best":"")+'">'+
lap(c.best)+'</td><td class="dim">'+gap+"</td>"+(d.fuel?"<td>"+c.pits+"</td>":"")+"</tr>"}).join("");
$("idle").innerHTML=d.tracks.map(x=>"<div><span>"+esc(x.name)+'</span><span class="best">'+(x.record?lap(x.record)+" &nbsp;"+esc(x.by):t.none)+"</span></div>").join("");
$("rec").textContent=d.record?((d.newRecord?t.newRecord:t.record)+": "+lap(d.record)+"  "+d.recordBy):"";
}
async function tick(){try{const r=await fetch("/api/state",{cache:"no-store"});render(await r.json())}
catch(e){$("cu").textContent="offline";$("cu").className="off"}
setTimeout(tick,500)}
tick();
</script></body></html>)HTML";

static const char UPDATE_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Firmware-Update</title>
<style>body{background:#0f1318;color:#f2f4f7;font-family:system-ui,sans-serif;padding:1.5rem;max-width:32rem}
input,button{font-size:1rem;margin:.6rem 0}button{background:#e10600;color:#fff;border:0;border-radius:8px;padding:.7rem 1.4rem}
a{color:#8a96a3}progress{width:100%}</style></head><body>
<h2>Firmware-Update</h2>
<p>Version %VERSION%. Datei <code>firmware.bin</code> aus <code>.pio/build/esp32s3/</code> w&auml;hlen.<br>
Select <code>firmware.bin</code> from <code>.pio/build/esp32s3/</code>.</p>
<input type="file" id="f" accept=".bin"><br><button id="b">Upload</button><br>
<progress id="p" value="0" max="100" hidden></progress><p id="m"></p><p><a href="/">&larr; Monitor</a></p>
<script>
document.getElementById("b").onclick=()=>{const f=document.getElementById("f").files[0];if(!f)return;
const x=new XMLHttpRequest(),p=document.getElementById("p"),m=document.getElementById("m");p.hidden=false;
x.upload.onprogress=e=>{p.value=e.loaded/e.total*100};
x.onload=()=>{m.textContent=x.status==200?"OK - Neustart / restarting ...":"Fehler / failed: "+x.responseText;
if(x.status==200)setTimeout(()=>location.href="/",8000)};
x.onerror=()=>{m.textContent="Fehler / failed"};
const d=new FormData();d.append("firmware",f);x.open("POST","/update");x.send(d)};
</script></body></html>)HTML";
