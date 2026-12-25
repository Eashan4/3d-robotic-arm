// Control page served by the ESP32.
#pragma once
static const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang=en><head>
<meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name=theme-color content="#12403a">
<title>Robotic arm</title>
<style>
:root{--enamel:#d5ddd8;--panel:#edf2ee;--ink:#14302c;--soft:#4c655f;--line:#b3c1ba;--teal:#0f6457;--deep:#12403a;--amber:#f2a516;--red:#b92f1c}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;background:var(--enamel);color:var(--ink);font:16px/1.4 "Avenir Next","Roboto","Segoe UI",sans-serif;font-variant-numeric:tabular-nums;-webkit-user-select:none;user-select:none}
button,input,summary{font:inherit;color:inherit;touch-action:manipulation}
button{min-height:46px;padding:8px 12px;border:1px solid var(--line);border-radius:8px;background:#fff;font-weight:600;cursor:pointer}
button:active{background:var(--enamel);transform:translateY(1px)}
button:disabled{opacity:.45}
:focus-visible{outline:3px solid var(--amber);outline-offset:2px}
.main{background:var(--teal);border-color:var(--teal);color:#fff}.main:active{background:var(--deep)}
.stop{background:var(--red);border-color:var(--red);color:#fff}.stop:active{background:#8f2212}
input[type=range]{width:100%;height:32px;accent-color:var(--teal);margin:0}
input[type=number]{-webkit-user-select:text;user-select:text}
header{display:flex;align-items:center;gap:12px;padding:10px 16px;padding-top:max(10px,env(safe-area-inset-top));background:var(--deep);color:#fff}
h1{font-size:18px;margin:0;flex:1}
#link{font-size:14px;display:flex;align-items:center;gap:7px}
#link::before{content:"";width:10px;height:10px;border-radius:50%;background:#ff7a5f}
#link.on::before{background:#7fe0a4}
header .stop{min-height:40px;padding:4px 20px}
#view{position:sticky;top:0;z-index:2;background:#000}
#cam{display:block;width:100%;aspect-ratio:4/3;object-fit:contain}
#cam:not([src]){visibility:hidden}
#cs{position:absolute;inset:0;display:grid;place-items:center;padding:24px;text-align:center;color:#d5ddd8}
#cs:empty{display:none}
section,details{padding:14px 16px;border-bottom:1px solid var(--line)}
h2,summary{font-size:16px;font-weight:700;margin:0 0 10px}
summary{margin:0;cursor:pointer;padding:6px 0}
.seg{display:grid;grid-auto-flow:column;grid-auto-columns:1fr;background:var(--panel);border:1px solid var(--line);border-radius:8px;padding:3px}
.seg button{border:0;background:none;min-height:40px;padding:4px;border-radius:6px;font-size:15px}
.seg button.on{background:var(--deep);color:#fff}
.b{display:flex;gap:8px}.b button{flex:1}
.line{display:flex;align-items:center;gap:12px;margin-top:10px}
.line>span:first-child{flex:none;width:58px;font-weight:600}
#lb{flex:none;width:74px}#lb.on{background:var(--amber);border-color:var(--amber)}
#light{accent-color:var(--amber)}
.pads{display:flex;justify-content:space-around;gap:16px;margin-top:14px}
.padbox{text-align:center;font-size:14px;color:var(--soft)}
.pad{width:min(40vw,168px);aspect-ratio:1;border-radius:50%;margin-bottom:6px;position:relative;touch-action:none;border:2px solid var(--deep);
 background:linear-gradient(var(--line),var(--line)) center/1px 76% no-repeat,linear-gradient(var(--line),var(--line)) center/76% 1px no-repeat,var(--panel)}
.pad i{position:absolute;left:50%;top:50%;width:38%;height:38%;margin:-19%;border-radius:50%;background:var(--teal);border:3px solid #fff;box-shadow:0 0 0 2px var(--deep)}
.pad i.act{background:var(--amber)}
body[data-m=joy] #L2,body[data-m=btn] #L1{display:none}
#cards{margin-top:10px}
.card{display:flex;align-items:center;gap:8px;padding:5px 0}
.card .cn{flex:1;font-weight:600}.card .av{width:56px;text-align:right;font-size:20px;font-weight:700}
.card button{width:62px;font-size:24px;line-height:1}
.card.off{opacity:.45}.card.off button{pointer-events:none}.card.off .cn::after{content:" (off)";font-weight:400}
#pose{display:grid;grid-template-columns:150px 1fr;gap:14px;align-items:center}
#fig{width:100%;background:var(--panel);border:1px solid var(--line);border-radius:8px}
dl{margin:0;display:grid;grid-template-columns:1fr auto;gap:3px 10px}dt{color:var(--soft)}dd{margin:0;font-weight:700;text-align:right}
dd.hit{color:#8a4b00}
#steps{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:10px;color:var(--soft)}
#steps button{color:var(--ink);width:46px;padding:0}#steps button.now{background:var(--amber);border-color:var(--amber)}
.hint{font-size:14px;color:var(--soft);margin:8px 0}
.cr{border-top:1px solid var(--line);padding:10px 0;display:flex;flex-wrap:wrap;gap:8px 14px;align-items:center;font-size:14px}
.cr b{width:100%;font-size:15px}.cr label{display:flex;align-items:center;gap:5px}
.cr input[type=number]{width:62px;height:38px;padding:4px 6px;border:1px solid var(--line);border-radius:6px;background:#fff}
.cr input[type=checkbox],#loop{width:20px;height:20px;accent-color:var(--teal)}
.cr button{min-height:38px;padding:2px 9px;font-size:13px}
#cmsg{min-height:22px;margin-top:8px;font-size:14px}
@media(min-width:900px){
 main{display:grid;grid-template-columns:minmax(0,1.5fr) minmax(360px,1fr);align-items:start;max-width:1280px;margin:auto}
 #view{grid-column:1;grid-row:1/span 9;top:0}main>:not(#view){grid-column:2}
 #cam{max-height:100vh}}
@media(orientation:landscape) and (max-height:520px) and (max-width:899px){
 header{padding:4px 16px}header .stop{min-height:34px}
 #view{margin:0 150px;position:relative}#cam{height:calc(100vh - 46px);aspect-ratio:auto}
 body[data-m=joy] .pads{position:absolute;top:46px;left:0;right:0;height:calc(100vh - 46px);align-items:center;justify-content:space-between;margin:0;padding:0 10px}
 .pad{width:128px}}
</style></head><body data-m=joy>
<header><h1>Robotic arm</h1><span id=link role=status>Connecting</span><button class=stop onclick=halt()>Stop</button></header>
<main>
<div id=view><img id=cam alt="Live view from the arm camera"><div id=cs role=status>Starting camera</div></div>

<section aria-label="Camera and light">
 <div class=seg id=q><button data-q=qvga>Smooth</button><button data-q=vga>Normal</button><button data-q=svga>Sharp</button><button data-q=uxga>Max</button></div>
 <div class=line><span id=ll>Light</span><button id=lb aria-pressed=false onclick=lamp()>Off</button><input id=light type=range min=5 max=255 value=255 aria-label="Light brightness"></div>
</section>

<section aria-label="Move the arm">
 <div class=seg><button id=tj onclick="mode('joy')">Sticks</button><button id=tb onclick="mode('btn')">Buttons</button></div>
 <div id=L1><div class=pads>
  <div class=padbox><div class=pad id=PL><i></i></div>Base, shoulder</div>
  <div class=padbox><div class=pad id=PR><i></i></div>Claw, elbow</div>
 </div></div>
 <div id=L2><div id=cards></div><div class=line><span>Step</span><div class="seg chips" style="flex:1"><button data-s=1>1°</button><button data-s=5>5°</button><button data-s=10>10°</button></div></div></div>
 <div class=b style="margin-top:14px"><button onclick="claw(HI[3])">Open claw</button><button onclick="claw(LO[3])">Close claw</button><button onclick="home()">Home</button></div>
 <div class=line><span>Speed</span><input id=spd type=range min=30 max=180 value=90 aria-label="Speed"></div>
</section>

<section id=pose aria-label="Arm position">
 <svg id=fig viewBox="0 0 150 130" aria-hidden=true>
  <path d="M8 118H142" stroke="#b3c1ba" stroke-width=2 />
  <g id=beam fill="#f2a516"></g>
  <path d="M52 118v-12h36v12z" fill="#12403a"/><path id=dial stroke="#f2a516" stroke-width=3 stroke-linecap=round />
  <g fill=none stroke-linecap=round><path id=k1 stroke="#0f6457" stroke-width=11 /><path id=k2 stroke="#0f6457" stroke-width=8 /><path id=k3 stroke="#14302c" stroke-width=3.5 /></g>
  <g fill="#edf2ee" stroke="#12403a" stroke-width=2><circle id=j1 r=4 /><circle id=j2 r=4 /></g>
 </svg>
 <dl id=read></dl>
</section>

<section>
 <h2>Pick and place</h2>
 <div id=steps></div>
 <div class=b><button onclick=save()>Save position</button><button onclick=del()>Undo last</button><button onclick=clr()>Clear</button></div>
 <div class=b style="margin-top:8px;align-items:center"><button class=main id=play onclick=play()>Play steps</button><label class=cr style="border:0;padding:0 8px"><input type=checkbox id=loop> Repeat</label></div>
</section>

<details><summary>Arm setup</summary>
 <p class=hint>Limits are in degrees. "Use now" copies the current angle. For the claw, min is closed and max is open. A motor switched off goes limp and holds nothing.</p>
 <div id=cfg></div>
 <div class=b><button class=main onclick=saveCfg()>Save setup</button><button onclick=resetCfg()>Restore defaults</button></div>
 <div id=cmsg role=status></div>
</details>
</main>
<script>
const $=id=>document.getElementById(id),all=q=>document.querySelectorAll(q);
const CAM="192.168.4.2",NAMES=["Base","Shoulder","Elbow","Claw"];
let LO=[0,0,0,50],HI=[180,180,180,130],HOME=[90,90,90,130],REV=[0,0,0,0],EN=[1,1,1,1];   // replaced by the arm's saved setup
let a=[...HOME],dirty=false,spd=90,step=5,playing=false,steps=[],lit=0;
try{steps=JSON.parse(localStorage.steps||"[]")}catch(e){}
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const get=(u,ms)=>{const c=new AbortController(),t=setTimeout(()=>c.abort(),ms);return fetch(u,{signal:c.signal,cache:"no-store"}).then(r=>{if(!r.ok)throw 0;return r.text()}).finally(()=>clearTimeout(t))};
const ok=g=>{$("link").className=g?"on":"";$("link").textContent=g?"Connected":"Arm not responding"};
const api=u=>get(u,3000).then(t=>{ok(1);return t},e=>{ok(0);throw e});
const cl=(v,i)=>Math.min(HI[i],Math.max(LO[i],v));

// ---- arm drawing: illustrates the joint angles, beams show the claw lights ----
const P=(x,y,l,d)=>[x+l*Math.cos(d*Math.PI/180),y-l*Math.sin(d*Math.PI/180)];
$("read").innerHTML=NAMES.map((n,i)=>"<dt>"+n+"<dd id=v"+i+">").join("")+"<dt>Front sensor<dd id=ir0>–<dt>Second sensor<dd id=ir1>–";
function show(){
  a.forEach((v,i)=>{$("v"+i).textContent=$("av"+i).textContent=Math.round(v)+"°"});
  const s=180-a[1],[x1,y1]=P(70,102,40,s),f=s-a[2],[x2,y2]=P(x1,y1,34,f),o=6+20*(a[3]-LO[3])/Math.max(1,HI[3]-LO[3]);
  const line=(i,x,y,u,w)=>$(i).setAttribute("d","M"+x+" "+y+"L"+u+" "+w);
  line("k1",70,102,x1,y1);line("k2",x1,y1,x2,y2);
  const tip=k=>{const[m,n]=P(x2,y2,8,f+k*(30+o));return[...P(m,n,9,f+k*o*.4),m,n]},t=[tip(1),tip(-1)];
  $("k3").setAttribute("d",t.map(p=>"M"+x2+" "+y2+"L"+p[2]+" "+p[3]+"L"+p[0]+" "+p[1]).join(""));
  $("beam").innerHTML=t.map((p,i)=>{const d=f+(i?-1:1)*o*.4;return"<path d='M"+p[0]+" "+p[1]+"L"+P(p[0],p[1],46,d+9)+"L"+P(p[0],p[1],46,d-9)+"Z'/>"}).join("");
  $("beam").style.opacity=lit?.15+.5*lit/255:0;
  const[u,w]=P(70,112,12,180-a[0]);line("dial",70,112,u,112);
  $("j1").setAttribute("cx",70);$("j1").setAttribute("cy",102);$("j2").setAttribute("cx",x1);$("j2").setAttribute("cy",y1)}

// ---- motion ----
const send=()=>api("/p?a="+a.map(v=>v.toFixed(1)).join(","));
function goTo(p){a=p.map((v,i)=>EN[i]?cl(v,i):a[i]);show();return send()}   // motors that are off keep their value
const quiet=p=>p.catch(()=>{});
const claw=v=>{if(!playing)quiet(goTo([a[0],a[1],a[2],v]))},home=()=>{if(!playing)quiet(goTo(HOME))};
function bump(i,d){if(playing||!EN[i])return;a[i]=cl(a[i]+d,i);dirty=true}
const sync=s=>{a=[1,2,3,4].map(i=>+s[i]);show()};
function halt(){playing=false;dirty=false;quiet(api("/stop").then(poll).then(sync))}

// state: "moving,base,shoulder,elbow,claw,ir1,ir2,light"
function poll(){return api("/st").then(t=>{const s=t.split(",");
  [5,6].forEach((k,i)=>{const h=s[k]=="1";$("ir"+i).className=h?"hit":"";$("ir"+i).textContent=h?"Object":"Clear"});
  if(document.activeElement!=$("light"))lampShow(+s[7]);return s})}
async function idle(){while(playing){await sleep(120);if((await poll())[0]=="0")return}}

function mode(m){document.body.dataset.m=m;$("tj").classList.toggle("on",m=="joy");$("tb").classList.toggle("on",m=="btn");
  try{localStorage.mode=m}catch(e){}}
let m0="joy";try{m0=localStorage.mode||"joy"}catch(e){}
mode(m0);

// sticks: each one moves one motor at a time (the stronger direction wins)
function stick(el,v){const k=el.firstElementChild;
  const mv=e=>{const r=el.getBoundingClientRect(),h=r.width/2;
    let x=(e.clientX-r.left-h)/h,y=(e.clientY-r.top-h)/h,m=Math.hypot(x,y);
    if(m>1){x/=m;y/=m}
    if(Math.abs(x)>=Math.abs(y))y=0;else x=0;
    v.x=Math.abs(x)<.15?0:x;v.y=Math.abs(y)<.15?0:-y;
    k.className="act";k.style.transform="translate("+x*h*.6+"px,"+y*h*.6+"px)"};
  el.onpointerdown=e=>{el.setPointerCapture(e.pointerId);mv(e)};
  el.onpointermove=e=>{if(el.hasPointerCapture(e.pointerId))mv(e)};
  el.onpointerup=el.onpointercancel=()=>{v.x=v.y=0;k.className="";k.style.transform=""};}
const L={x:0,y:0},R={x:0,y:0};stick($("PL"),L);stick($("PR"),R);

// buttons: hold to repeat
$("cards").innerHTML=NAMES.map((n,i)=>"<div class=card><span class=cn>"+n+"</span><button aria-label='"+n+" down' data-i="+i+" data-d=-1>−</button><span class=av id=av"+i+"></span><button aria-label='"+n+" up' data-i="+i+" data-d=1>+</button></div>").join("");
let hold1,hold2;
const release=()=>{clearTimeout(hold1);clearInterval(hold2)};
$("cards").onpointerdown=e=>{const b=e.target.closest("button");if(!b)return;release();
  const f=()=>bump(+b.dataset.i,+b.dataset.d*step);f();
  hold1=setTimeout(()=>{hold2=setInterval(f,90)},350)};
$("cards").onclick=e=>{const b=e.target.closest("button");if(b&&e.detail==0)bump(+b.dataset.i,+b.dataset.d*step)};   // keyboard
document.addEventListener("pointerup",release);document.addEventListener("pointercancel",release);
document.oncontextmenu=e=>{if(e.target.closest("#cards,.pad"))e.preventDefault()};
const pick=(q,b)=>all(q).forEach(c=>c.classList.toggle("on",c==b));
all("[data-s]").forEach(b=>b.onclick=()=>{step=+b.dataset.s;pick("[data-s]",b)});
pick("[data-s]",document.querySelector("[data-s='5']"));

let t0=performance.now(),last=0,busy=false;
(function tick(t){const dt=Math.min((t-t0)/1000,.1);t0=t;
  if(!playing)[[0,L.x],[1,L.y],[2,R.y],[3,R.x]].forEach(([i,d])=>{if(d&&EN[i]){a[i]=cl(a[i]+d*spd*dt,i);dirty=true}});
  if(dirty&&!busy&&t-last>40){last=t;dirty=false;busy=true;show();quiet(send()).then(()=>busy=false)}   // one request at a time: old moves never queue up
  requestAnimationFrame(tick)})(t0);
$("spd").oninput=e=>spd=+e.target.value;
$("spd").onchange=()=>quiet(api("/spd?v="+spd*2));

// ---- claw lights ----
function lampShow(v){if(v==lit)return;lit=v;$("lb").textContent=v?"On":"Off";$("lb").classList.toggle("on",!!v);$("lb").setAttribute("aria-pressed",!!v);if(v)$("light").value=v;show()}
const lampSet=v=>quiet(api("/light?v="+v).then(()=>lampShow(v)));
const lamp=()=>lampSet(lit?0:+$("light").value);
$("light").onchange=e=>{lampSet(+e.target.value);e.target.blur()};

// ---- camera: video comes straight from the camera board, not through this page's server ----
const cam=$("cam");let boot="",fails=0;
function video(on){if(on){cam.src="http://"+CAM+":81/stream?"+Date.now();$("cs").textContent=""}else{boot="";cam.removeAttribute("src")}}
async function camPoll(){
  if(!document.hidden)try{const[id,size]=(await get("http://"+CAM+"/info",2500)).split(",");fails=0;
    pick("[data-q]",document.querySelector("[data-q='"+size+"']"));
    if(id!=boot){boot=id;video(1)}}
  catch(e){if(++fails>1){video(0);$("cs").textContent="No camera yet. Check that the camera board has power. It reconnects by itself."}}
  setTimeout(camPoll,2000)}
cam.onerror=()=>{if(cam.hasAttribute("src")){video(0);$("cs").textContent="Reconnecting to camera"}};
document.addEventListener("visibilitychange",()=>{if(document.hidden)video(0)});   // frees the stream for another phone
all("[data-q]").forEach(b=>b.onclick=()=>quiet(get("http://"+CAM+"/size?v="+b.dataset.q,4000).then(()=>pick("[data-q]",b))));

// ---- pick and place ----
function render(n){$("steps").innerHTML=steps.map((p,i)=>"<button "+(i===n?"class=now ":"")+"aria-label='Go to step "+(i+1)+"' onclick=go("+i+")>"+(i+1)+"</button>").join("")||"Move the arm, then save each position in order.";
  try{localStorage.steps=JSON.stringify(steps)}catch(e){}}
const go=i=>{if(!playing)quiet(goTo(steps[i]))};
const save=()=>{steps.push([...a]);render()},del=()=>{steps.pop();render()},clr=()=>{if(!playing){steps=[];render()}};
async function play(){
  if(playing||!steps.length)return;playing=true;$("play").disabled=true;$("play").textContent="Playing";
  try{do{for(let i=0;i<steps.length&&playing;i++){render(i);await goTo(steps[i]);await idle();await sleep(400)}}while(playing&&$("loop").checked)}catch(e){}
  playing=false;$("play").disabled=false;$("play").textContent="Play steps";render()}

// ---- setup ----
$("cfg").innerHTML=NAMES.map((n,i)=>"<div class=cr><b>"+n+"</b>"+
  [["lo","Min"],["hi","Max"],["home","Home"]].map(([k,t])=>"<label>"+t+"<input type=number min=0 max=180 id="+k+i+"></label><button onclick=\"now('"+k+"',"+i+")\">Use now</button>").join("")+
  "<label><input type=checkbox id=rev"+i+">Reverse</label><label><input type=checkbox id=en"+i+">Motor on</label></div>").join("")+
  "<div class=cr><b>Pulse width (µs)</b><label>At 0°<input type=number id=us0></label><label>At 180°<input type=number id=us1></label></div>";
const now=(k,i)=>$(k+i).value=Math.round(a[i]);
function load(t){const c=t.split(",").map(Number);
  for(let i=0;i<4;i++){LO[i]=c[i*4];HI[i]=c[i*4+1];HOME[i]=c[i*4+2];REV[i]=c[i*4+3];EN[i]=c[18+i];
    $("lo"+i).value=LO[i];$("hi"+i).value=HI[i];$("home"+i).value=HOME[i];$("rev"+i).checked=!!REV[i];
    $("en"+i).checked=!!EN[i];all(".card")[i].classList.toggle("off",!EN[i])}
  $("us0").value=c[16];$("us1").value=c[17];
  a=a.map((v,i)=>cl(v,i));show()}
const msg=t=>$("cmsg").textContent=t;
function saveCfg(){const c=[];
  for(let i=0;i<4;i++)c.push($("lo"+i).value,$("hi"+i).value,$("home"+i).value,$("rev"+i).checked?1:0);
  c.push($("us0").value,$("us1").value);
  for(let i=0;i<4;i++)c.push($("en"+i).checked?1:0);
  api("/cfgset?c="+c.join(",")).then(()=>api("/cfg")).then(load).then(()=>msg("Setup saved on the arm."))
    .catch(()=>msg("Not saved. Min must be below max, home must be between them, and all must be 0 to 180. Pulse: 300 to 1500 at 0°, 1500 to 2700 at 180°."))}
const resetCfg=()=>api("/cfgreset").then(()=>api("/cfg")).then(load).then(()=>msg("Defaults restored.")).catch(()=>msg("Not restored. Check the connection to the arm."));

// ---- start ----
render();show();
quiet(api("/cfg").then(load).then(poll).then(sync));
quiet(api("/spd?v="+spd*2));
setInterval(()=>{if(!playing&&!document.hidden)quiet(poll())},700);
camPoll();
</script></body></html>)HTML";
