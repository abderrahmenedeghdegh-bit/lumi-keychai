// LUMI Keychain — v1.0.0-beta
// SPDX-License-Identifier: GPL-3.0-only
// See README.md for wiring, dependencies and testing status.
#include <Wire.h>
#include <math.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <FluxGarage_RoboEyes.h>
Adafruit_SH1106G display(128,64,&Wire,-1);
RoboEyes<Adafruit_SH1106G> eyes(display);
WebServer server(80);
Preferences prefs;
const char* SSID="LUMI";
const char* PASSWORD="12345678";
// ESP32-C3 wiring; change these for other boards.
constexpr int TOUCH = 3;
constexpr int SDA_PIN = 8;
constexpr int SCL_PIN = 9;
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr uint32_t DEBOUNCE_MS = 25;
constexpr uint32_t HEART_FRAME_MS = 33;
bool storageReady = false;
String petName="LUMI";
int ew=38,eh=42,er=12,gap=12;
bool autoBlink=true, wandering=true;
int faceMood=0; // 0 = neutral, 1 = happy, 2 = sleepy
bool wifiOn=false, asleep=false, reacting=false, heartMode=false;
uint32_t lastHeartFrame=0;
uint32_t lastActivity=0,reactionStart=0,reactionDuration=0;
const uint32_t TAP_WINDOW=350,HOLD=900,WIFI_HOLD=5000,SLEEP_AFTER=120000;
bool rawTouch=false,stableTouch=false,wakeOnly=false;
uint32_t rawChanged=0,pressedAt=0,releasedAt=0;
int taps=0;

// Offline dashboard: no external assets required.
const char PAGE[] PROGMEM=R"HTML(
<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><meta name="theme-color" content="#111322"><title>LUMI Studio</title>
<style>
:root{color-scheme:dark;--ink:#f5f4ff;--muted:#b8bed5;--line:#ffffff26;--glass:#ffffff0c;--accent:#c5b6ff;--mint:#a1efdb;--bg:#111322}*{box-sizing:border-box}body{margin:0;min-height:100vh;color:var(--ink);background:radial-gradient(ellipse at 8% 0%,#554078 0,transparent 48%),radial-gradient(ellipse at 100% 65%,#17555d 0,transparent 50%),var(--bg);background-attachment:fixed;font:15px/1.5 system-ui,-apple-system,sans-serif}main{max-width:900px;margin:auto;padding:24px 18px 110px}header,.between,.line{display:flex;align-items:center;justify-content:space-between;gap:12px}header{margin-bottom:30px}.brand{display:flex;align-items:center;gap:11px}.mark{display:flex;gap:5px;background:#080a12;border:1px solid var(--line);padding:10px;border-radius:14px}.mark i{width:8px;height:15px;background:white;border-radius:4px}.word{font-size:23px;font-weight:750;letter-spacing:-1px;line-height:1}.eyebrow{font-size:10px;letter-spacing:1.8px;text-transform:uppercase;color:var(--muted)}.status{border:1px solid var(--line);border-radius:99px;padding:7px 10px;font-size:11px;display:flex;align-items:center;gap:7px;background:#ffffff08}.dot{width:7px;height:7px;border-radius:50%;background:#f5bf85}.status.online .dot{background:var(--mint);box-shadow:0 0 10px #a1efdb80}.status.offline .dot{background:#ff9898}h1{font-size:clamp(30px,6vw,46px);line-height:1.1;letter-spacing:-1.8px;margin:6px 0 10px}h2{font-size:18px;margin:0 0 4px;letter-spacing:-.4px}p{margin:0;color:var(--muted);font-size:13px}.layout{display:grid;grid-template-columns:1fr 1fr;gap:16px;margin-top:22px;align-items:start}.stack{display:grid;gap:16px;min-width:0}.glass{padding:20px;border:1px solid var(--line);background:linear-gradient(145deg,#ffffff12,#ffffff06);border-radius:25px;box-shadow:0 18px 45px #0002;-webkit-backdrop-filter:blur(20px);backdrop-filter:blur(20px)}.screen{margin:18px 0 12px;background:#070910;border:1px solid #ffffff18;border-radius:22px;padding:14px;box-shadow:inset 0 0 30px #0008}.screen svg{display:block;width:100%;max-width:320px;margin:auto}.eye{fill:#fff;transition:x .18s,y .18s,width .18s,height .18s,rx .18s;transform-box:fill-box;transform-origin:center;animation:blink 5s infinite}.gaze{animation:gaze 8s ease-in-out infinite}.face[data-mode=sleepy] .eye{transform:scaleY(.35);animation:none}.face[data-mode=happy] .eye{animation:wink .8s ease-in-out}.face[data-mode=laugh] .gaze{animation:laugh .22s ease-in-out infinite}.face[data-mode=surprise] .gaze{animation:confused .45s ease-in-out infinite}.face[data-mode=heart] .gaze{display:none}.hearts{display:none;fill:white}.face[data-mode=heart] .hearts{display:block}.heart{transform-box:fill-box;transform-origin:center;animation:pulse .56s ease-in-out infinite}@keyframes blink{0%,91%,100%{transform:scaleY(1)}94%{transform:scaleY(.08)}}@keyframes gaze{0%,100%{transform:translateX(0)}25%{transform:translateX(var(--travel,7px))}65%{transform:translateX(calc(-1 * var(--travel,7px)))}}@keyframes wink{0%,100%{transform:scaleY(1)}45%{transform:scaleY(.13)}}@keyframes laugh{50%{transform:translateY(3px)}}@keyframes confused{25%{transform:translateX(-3px)}75%{transform:translateX(3px)}}@keyframes pulse{50%{transform:scale(.86)}}.face.no-blink .eye{animation:none}.face.no-idle .gaze{animation:none}.face[data-mood="2"][data-mode="idle"] .eye{opacity:.65}.face[data-mood="1"][data-mode="idle"] .eye{opacity:.9}.petname{text-align:center;font-size:24px;font-weight:700;overflow-wrap:anywhere}.center{text-align:center}.tag{font-size:10px;color:var(--mint);letter-spacing:1px;text-transform:uppercase}.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:9px;margin-top:14px}button,input,select{font:inherit}select{width:100%;color:var(--ink);background:#202338;border:1px solid var(--line);border-radius:13px;padding:12px;min-height:46px}input[type=checkbox]{width:20px;height:20px;accent-color:var(--accent)}button{color:var(--ink);border:1px solid var(--line);border-radius:14px;background:#ffffff0a;padding:12px;cursor:pointer;min-height:44px;transition:background .15s,transform .15s}button:hover{background:#ffffff19}button:active{transform:scale(.98)}button:disabled{opacity:.45;cursor:not-allowed}button:focus-visible,input:focus-visible{outline:2px solid var(--accent);outline-offset:3px}.reaction{display:flex;align-items:center;gap:10px;text-align:left}.reaction b{font-size:20px;color:var(--accent)}.reaction small{display:block;color:var(--muted);font-size:10px}.field{margin-top:16px}.field label{display:flex;justify-content:space-between;align-items:center;font-size:13px;font-weight:600;margin-bottom:8px}input[type=text]{width:100%;border:1px solid var(--line);border-radius:13px;background:#0003;color:var(--ink);padding:12px;min-height:46px}input[type=range]{width:100%;margin:0;accent-color:var(--accent);cursor:pointer;min-height:28px}output{color:var(--accent);font-variant-numeric:tabular-nums;font-size:12px}.presets{grid-template-columns:repeat(3,minmax(0,1fr))}.preset{padding:9px 4px;font-size:11px}.preset svg{display:block;width:100%;max-width:70px;margin:0 auto 4px;fill:white}.preset.active{border-color:var(--accent);background:#c5b6ff25}.subtle{font-size:12px;color:var(--muted)}.link{border:0;background:none;color:var(--accent);font-size:12px;padding:5px;min-height:32px}.guide{display:grid;gap:0;margin-top:12px}.guide div{display:flex;justify-content:space-between;gap:10px;padding:9px 0;border-bottom:1px solid var(--line);font-size:12px}.guide div:last-child{border:0}.guide span{color:var(--muted)}.dock{position:fixed;bottom:0;left:0;right:0;z-index:5;background:#121526e8;border-top:1px solid var(--line);backdrop-filter:blur(20px);padding:12px 18px calc(12px + env(safe-area-inset-bottom))}.dockinner{max-width:864px;margin:auto;display:flex;align-items:center;justify-content:space-between;gap:12px}.primary{background:linear-gradient(120deg,#bba8ff,#8cdbd6);color:#161729;border:0;font-weight:750;min-width:132px}.primary:hover{background:linear-gradient(120deg,#d0c3ff,#b5eee9)}#message{font-size:12px;overflow-wrap:anywhere;max-width:48ch}#message.error{color:#ffb5b5}#message.success{color:var(--mint)}.hint{margin-top:9px;font-size:11px}.footer{margin-top:20px;text-align:center}.tools{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px}.tools button{font-size:12px;flex:1}.status button{padding:0;min-height:0;border:none;background:none;color:inherit;font-size:inherit}@media(max-width:650px){.layout{grid-template-columns:1fr}header{margin-bottom:22px}.glass{padding:18px}.dockinner{align-items:center}}@media(prefers-reduced-motion:reduce){*,*::before,*::after{animation:none!important;transition:none!important}}
</style></head><body><main>
<header><div class="brand"><span class="mark" aria-hidden="true"><i></i><i></i></span><div><div class="word">lumi.</div><div class="eyebrow">Studio / DIY Active</div></div></div><div class="status" id="connection"><span class="dot"></span><button id="connectionText" type="button" title="Check connection">Connecting</button></div></header>
<div class="eyebrow">Your pocket companion</div><h1>Small device.<br>Big personality.</h1><p>Make LUMI yours, one little detail at a time.</p>
<div class="layout"><div class="stack"><section class="glass"><div class="between"><div><h2>Meet LUMI</h2><p>Animated shape preview</p></div><span class="tag" id="previewMood">Idle</span></div><div class="screen"><svg class="face" id="face" viewBox="0 0 128 64" data-mode="idle" role="img" aria-label="Animated pet eyes"><g class="gaze"><rect class="eye" id="left"/><rect class="eye" id="right"/></g><g class="hearts"><path class="heart" d="M37 46 C-3 18 24 5 37 23 C50 5 77 18 37 46Z"/><path class="heart" d="M91 46 C51 18 78 5 91 23 C104 5 131 18 91 46Z"/><path d="M59 52 Q64 60 69 52" stroke="white" stroke-width="2" stroke-linecap="round" fill="none"/></g></svg></div><div class="petname" id="previewName">LUMI</div><p class="center">Your preview updates as you edit.</p></section>
<section class="glass"><h2>Say hello</h2><p>Send a little affection to your real LUMI.</p><div class="grid" id="reactions"><button class="reaction" data-action="1" disabled><b>✦</b><span>Pet<small>Happy wink</small></span></button><button class="reaction" data-action="2" disabled><b>☺</b><span>Laugh<small>Playful eyes</small></span></button><button class="reaction" data-action="3" disabled><b>?</b><span>Surprise<small>Confused eyes</small></span></button><button class="reaction" data-action="4" disabled><b>♥</b><span>Hug<small>Beating hearts</small></span></button><button class="reaction" data-action="5" disabled><b>☾</b><span>Sleepy<small>Time to rest</small></span></button><button class="reaction" data-action="6" disabled><b>✧</b><span>Excited<small>A happy laugh</small></span></button></div><p class="hint" id="reactionMessage" role="status" aria-live="polite">Connect to interact.</p></section>
<section class="glass"><h2>Touch guide</h2><p>One button, lots of personality.</p><div class="guide"><div><span>1 tap</span><b>Pet</b></div><div><span>2 taps</span><b>Laugh</b></div><div><span>3 taps</span><b>Surprise</b></div><div><span>Hold 0.9–5 s</span><b>Hearts</b></div><div><span>Hold 5 s or more</span><b>Toggle Wi-Fi</b></div><div><span>Idle for 2 min</span><b>Sleep</b></div></div></section></div>
<div class="stack"><section class="glass"><div class="between"><div><h2>Make it yours</h2><p>Choose a look or fine-tune the eyes.</p></div><button class="link" id="defaults" type="button">Reset look</button></div><form id="settings"><div class="field"><label for="name">Pet name</label><input id="name" name="name" type="text" value="LUMI" maxlength="20" required autocomplete="off" spellcheck="false"><p class="hint">Shown here and on the startup screen.</p></div><div class="field"><label>Eye presets</label><div class="grid presets" id="presets"></div></div>
<div class="field"><label for="w">Width <output id="wo"></output></label><input id="w" name="w" type="range" min="20" max="48" value="38"></div><div class="field"><label for="h">Height <output id="ho"></output></label><input id="h" name="h" type="range" min="16" max="48" value="42"></div><div class="field"><label for="r">Roundness <output id="ro"></output></label><input id="r" name="r" type="range" min="0" max="24" value="12"></div><div class="field"><label for="g">Spacing <output id="go"></output></label><input id="g" name="g" type="range" min="4" max="24" value="12"></div><div class="field"><label for="mood">Everyday expression</label><select id="mood" name="mood"><option value="0">Neutral</option><option value="1">Happy</option><option value="2">Sleepy</option></select></div><div class="field"><label><span>Automatic blinking</span><input id="blink" type="checkbox" checked></label><label><span>Look around</span><input id="idle" type="checkbox" checked></label></div></form><div class="tools"><button id="undo" disabled>Discard edits</button><button id="reload">Reload from pet</button></div><p class="hint">Settings change on the physical OLED only after you save.</p></section>
<section class="glass"><h2>Connection</h2><p>Everything stays local. No cloud or app needed.</p><div class="guide"><div><span>Network</span><b>LUMI</b></div><div><span>Password</span><b>12345678</b></div><div><span>Address</span><b>192.168.4.1</b></div></div><button id="copy" style="width:100%;margin-top:12px">Copy Wi-Fi details</button><p class="hint" id="copyMessage" role="status"></p></section></div></div><p class="footer">LUMI Keychain · by DIY Active · Made for little moments.</p></main>
<div class="dock"><div class="dockinner"><div><div class="eyebrow" id="editState">Loading settings</div><div id="message" role="status" aria-live="polite">Connecting to LUMI...</div></div><button class="primary" id="save" type="submit" form="settings" disabled>Save to LUMI</button></div></div>
<script>
'use strict';
const el=id=>document.getElementById(id), keys=['name','w','h','r','g','mood','blink','idle'], shapes=[['Classic',38,42,12,12],['Round',36,36,18,14],['Tall',30,48,10,18],['Chill',44,24,12,12],['Pixel',34,34,3,14],['Tiny',24,26,12,12]];
let saved=null,online=false,busy=false,checking=false,previewTimer=0,reactBusy=false;
function readForm(){return Object.fromEntries(keys.map(k=>[k,k==='name'?el(k).value.trim():(k==='blink'||k==='idle'?Number(el(k).checked):Number(el(k).value))]));}
function setForm(s){keys.forEach(k=>{if(k==='blink'||k==='idle')el(k).checked=Boolean(s[k]);else el(k).value=s[k];});draw();}
function dirty(){return saved!==null&&keys.some(k=>readForm()[k]!==saved[k]);}
function note(text,type=''){el('message').textContent=text;el('message').className=type;}
function updateControls(){el('save').disabled=!online||busy||!dirty();el('undo').disabled=!dirty()||busy;el('reload').disabled=busy;el('editState').textContent=busy?'Working…':!saved?'Not synchronized':dirty()?'Unsaved changes':'All changes saved';document.querySelectorAll('[data-action]').forEach(b=>b.disabled=!online||reactBusy);}
function connected(ok){online=ok;el('connection').className='status '+(ok?'online':'offline');el('connectionText').textContent=ok?'Connected':'Offline · retry';updateControls();}
function draw(){let {name,w,h,r,g,mood,blink,idle}=readForm();el('face').classList.toggle('no-blink',!blink);el('face').classList.toggle('no-idle',!idle);el('face').dataset.mood=mood;let maxR=Math.floor(Math.min(w,h)/2);el('r').max=maxR;if(r>maxR){r=maxR;el('r').value=r;}let x=(128-2*w-g)/2;el('face').style.setProperty('--travel',Math.min(7,Math.max(0,x-1))+'px');for(const [id,pos] of [['left',x],['right',x+w+g]]){for(const [k,v] of Object.entries({x:pos,y:(64-h)/2,width:w,height:h,rx:r}))el(id).setAttribute(k,v);}for(const k of ['w','h','r','g'])el(k+'o').textContent=el(k).value+' px';el('previewName').textContent=name||'LUMI';document.querySelectorAll('.preset').forEach((b,i)=>{let s=shapes[i];let active=[w,h,r,g].every((v,j)=>v===s[j+1]);b.classList.toggle('active',active);b.setAttribute('aria-pressed',String(active));});updateControls();}
function preset(w,h,r,g){el('r').max=24;Object.entries({w,h,r,g}).forEach(([k,v])=>el(k).value=v);draw();}
for(const [i,s] of shapes.entries()){let [n,w,h,r,g]=s,x=(128-2*w-g)/2,b=document.createElement('button');b.type='button';b.className='preset';b.innerHTML=`<svg viewBox="0 0 128 64" aria-hidden="true"><rect x="${x}" y="${(64-h)/2}" width="${w}" height="${h}" rx="${r}"/><rect x="${x+w+g}" y="${(64-h)/2}" width="${w}" height="${h}" rx="${r}"/></svg>${n}`;b.onclick=()=>preset(w,h,r,g);el('presets').append(b);}
async function request(path,options={}){const c=new AbortController(), timer=setTimeout(()=>c.abort(),4500);try{let r=await fetch(path,{cache:'no-store',...options,signal:c.signal});if(!r.ok){let e=new Error(await r.text()||'Request failed');e.http=true;throw e;}return await (path==='/settings'?r.json():r.text());}finally{clearTimeout(timer);}}
function normalize(s){return {name:String(s.name),w:Number(s.w),h:Number(s.h),r:Number(s.r),g:Number(s.g),mood:Number(s.mood),blink:Number(s.blink),idle:Number(s.idle)};}
async function load(force=false){if(busy||checking)return;if(force&&dirty()&&!confirm('Discard unsaved changes and reload from LUMI?'))return;checking=true;busy=true;updateControls();try{let s=normalize(await request('/settings'));saved=s;el('r').max=24;setForm(s);connected(true);note('Ready to personalize.','success');el('reactionMessage').textContent='Choose a reaction.';}catch(e){connected(false);note('Connect to the LUMI hotspot and retry.','error');}finally{checking=false;busy=false;updateControls();}}
async function check(){if(checking||busy||reactBusy||document.hidden)return;if(!saved){await load();return;}checking=true;try{let s=normalize(await request('/settings'));if(!dirty()){saved=s;el('r').max=24;setForm(s);}connected(true);}catch(e){connected(false);note('Connection lost. Your edits are kept.','error');}finally{checking=false;}}
el('settings').oninput=()=>{draw();if(dirty())note('Preview only — save to apply.');};el('defaults').onclick=()=>{preset(38,42,12,12);note('Default look selected. Save to apply.');};el('undo').onclick=()=>{if(saved){el('r').max=24;setForm(saved);note('Edits discarded.');}};el('reload').onclick=()=>load(true);el('connectionText').onclick=()=>check();
el('settings').onsubmit=async e=>{e.preventDefault();if(busy||!online||!dirty())return;busy=true;updateControls();const before=readForm();note('Saving to LUMI…');try{let s=normalize(await request('/settings',{method:'POST',body:new URLSearchParams(before)}));let during=readForm();saved=s;if(keys.every(k=>during[k]===before[k])){el('r').max=24;setForm(s);}connected(true);note(dirty()?'Saved. New edits are not yet saved.':'Saved to your LUMI.','success');}catch(e){if(!e.http)connected(false);note('Save failed: '+(e.http?e.message:'check Wi-Fi and retry.'),'error');}finally{busy=false;updateControls();}};
function preview(n){clearTimeout(previewTimer);el('face').dataset.mode='idle';void el('face').getBoundingClientRect();el('face').dataset.mode=['','happy','laugh','surprise','heart','sleepy','laugh'][n];el('previewMood').textContent=['','Happy','Laughing','Surprised','Loved','Sleepy','Excited'][n];previewTimer=setTimeout(()=>{el('face').dataset.mode='idle';el('previewMood').textContent='Idle';},n===4?3000:1800);}
async function react(n){if(!online||reactBusy)return;reactBusy=true;updateControls();try{await request('/react',{method:'POST',body:new URLSearchParams({action:n})});preview(n);el('reactionMessage').textContent=['','A little wink sent!','Laugh sent!','Surprise sent!','A hug sent to LUMI!','Sleepy face sent!','Excitement sent!'][n];}catch(e){if(!e.http)connected(false);el('reactionMessage').textContent='Could not send reaction. Try again.';}finally{reactBusy=false;updateControls();}}
document.querySelectorAll('[data-action]').forEach(b=>b.onclick=()=>react(Number(b.dataset.action)));
el('copy').onclick=async()=>{const text='Wi-Fi: LUMI\nPassword: 12345678\nhttp://192.168.4.1';try{if(navigator.clipboard&&window.isSecureContext)await navigator.clipboard.writeText(text);else{let t=document.createElement('textarea');t.value=text;t.style.position='fixed';t.style.opacity='0';document.body.append(t);t.select();let ok=document.execCommand('copy');t.remove();if(!ok)throw Error();}el('copyMessage').textContent='Connection details copied.';}catch(e){el('copyMessage').textContent='Copy manually: LUMI / 12345678 / 192.168.4.1';}};
draw();load();setInterval(check,15000);
</script></body></html>
)HTML";


void applyShape() {
  ew=constrain(ew,20,48);
  eh=constrain(eh,16,48);
  gap=constrain(gap,4,24);
  er=constrain(er,0,min(ew,eh)/2);
  eyes.setWidth(ew,ew);
  eyes.setHeight(eh,eh);
  eyes.setBorderradius(er,er);
  eyes.setSpacebetween(gap);
  eyes.setPosition(DEFAULT);
}
String safeName(String s) {
  String out;
  s.trim();
  for(unsigned int i=0;i<s.length()&&out.length()<20;i++) {
    char c=s[i];
    if(c>=32&&c<=126&&c!='"'&&c!='\\')out+=c;
  }
  return out.length()?out:String("LUMI");
}
void applyPersonality() {
  eyes.setMood(faceMood==1 ? HAPPY : faceMood==2 ? TIRED : DEFAULT);
  eyes.setAutoblinker(autoBlink ? ON : OFF,3,2);
  eyes.setIdleMode(wandering ? ON : OFF,2,3);
}
String settingsJson() {
  return String("{\"name\":\"")+petName+"\",\"w\":"+ew+",\"h\":"+eh+",\"r\":"+er+",\"g\":"+gap+",\"mood\":"+faceMood+",\"blink\":"+(autoBlink?1:0)+",\"idle\":"+(wandering?1:0)+"}";
}
void wakePet() {
  asleep=false;
  applyPersonality();
  eyes.open();
  lastActivity=millis();
}
void react(int n) {
  heartMode=(n==4);
  lastHeartFrame=millis()-HEART_FRAME_MS;
  wakePet();
  eyes.setIdleMode(OFF);
  eyes.setPosition(DEFAULT);
  eyes.setMood(n==5?TIRED:n==3?DEFAULT:HAPPY);
  if(n==1)eyes.blink(0,1);
  if(n==2||n==6)eyes.anim_laugh();
  if(n==3)eyes.anim_confused();
  reactionStart=millis();
  reactionDuration=n==4?3000:1800;
  reacting=true;
}
void startWifi() {
  WiFi.mode(WIFI_AP);
  wifiOn=WiFi.softAP(SSID,PASSWORD);
  if(wifiOn)server.begin();
  else WiFi.mode(WIFI_OFF);
}
void toggleWifi() {
  if(wifiOn) {
    server.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    wifiOn=false;
  }else startWifi();
  react(1);
}
// Reject malformed inputs rather than treating them as zero.
bool readInt(const char* key,int lo,int hi,int& value) {
  if(!server.hasArg(key)) return false;
  String input=server.arg(key);
  if(input.length()==0 || input.length()>3) return false;
  for(size_t i=0;i<input.length();++i) if(input[i]<'0'||input[i]>'9') return false;
  value=input.toInt();
  return value>=lo&&value<=hi;
}
void configureServer() {
  server.on("/",HTTP_GET,[]() {
    server.sendHeader("Cache-Control","no-store");server.send_P(200,"text/html; charset=utf-8",PAGE);
  });
  server.on("/settings",HTTP_GET,[]() {
    server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",settingsJson());
  });
  server.on("/settings",HTTP_POST,[]() {
    if(!server.hasArg("name")||!server.hasArg("w")||!server.hasArg("h")||!server.hasArg("r")||!server.hasArg("g")||!server.hasArg("mood")||!server.hasArg("blink")||!server.hasArg("idle")) {
      server.send(400,"text/plain","Missing settings");return;
    }
    if(!storageReady) {
      server.send(503,"text/plain","Storage unavailable");return;
    }
    const String nextName=safeName(server.arg("name")); int w,h,r,g,mood,blink,idle; if(!readInt("w",20,48,w)||!readInt("h",16,48,h)||!readInt("r",0,24,r)||!readInt("g",4,24,g)||!readInt("mood",0,2,mood)||!readInt("blink",0,1,blink)||!readInt("idle",0,1,idle)) {
      server.send(400,"text/plain","Invalid eye settings");return;
    }
    r=min(r,min(w,h)/2); bool ok=true; if(nextName!=petName) ok=(prefs.putString("name",nextName)>0)&&ok; if(w!=ew) ok=(prefs.putInt("w",w)==sizeof(int32_t))&&ok; if(h!=eh) ok=(prefs.putInt("h",h)==sizeof(int32_t))&&ok; if(r!=er) ok=(prefs.putInt("r",r)==sizeof(int32_t))&&ok; if(g!=gap) ok=(prefs.putInt("g",g)==sizeof(int32_t))&&ok;
    if(mood!=faceMood) ok=(prefs.putInt("mood",mood)==sizeof(int32_t))&&ok;
    if(bool(blink)!=autoBlink) ok=(prefs.putBool("blink",blink)==1)&&ok;
    if(bool(idle)!=wandering) ok=(prefs.putBool("idle",idle)==1)&&ok;
    // Reload even on partial storage failure so RAM and flash remain consistent.
    petName=safeName(prefs.getString("name","LUMI"));ew=prefs.getInt("w",38);eh=prefs.getInt("h",42);er=prefs.getInt("r",12);gap=prefs.getInt("g",12);faceMood=constrain(prefs.getInt("mood",0),0,2);autoBlink=prefs.getBool("blink",true);wandering=prefs.getBool("idle",true);applyShape();applyPersonality(); if(!ok) {
      server.send(500,"text/plain","Could not save all settings");return;
    }
    react(1);server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",settingsJson());
  });
  server.on("/react",HTTP_POST,[]() {
    int n;if(!readInt("action",1,6,n)) {
      server.send(400,"text/plain","Invalid action");return;
    }
    react(n);server.send(200,"text/plain","OK");
  });
}
void touchUpdate() {
  uint32_t now=millis();
  bool v=digitalRead(TOUCH);
  if(v!=rawTouch) {
    rawTouch=v;
    rawChanged=now;
  }
  if(rawTouch!=stableTouch&&now-rawChanged>=DEBOUNCE_MS) {
    stableTouch=rawTouch;
    if(stableTouch) {
      if(taps && rawChanged-releasedAt>=TAP_WINDOW) {
        int n=taps;
        taps=0;
        react(n);
      }
      pressedAt=now;
      wakeOnly=asleep;
      if(asleep) {
        taps=0;
        react(1);
      }
    }else {
      uint32_t held=now-pressedAt;
      if(held>=WIFI_HOLD) {
        taps=0;
        toggleWifi();
      }else if(held>=HOLD) {
        taps=0;
        react(4);
      }else if(!wakeOnly) {
        releasedAt=now;
        if(++taps>=3) {
          taps=0;
          react(3);
        }
      }
      wakeOnly=false;
      lastActivity=now;
    }
  }
  if(taps&&!stableTouch&&!rawTouch&&now-releasedAt>=TAP_WINDOW) {
    int n=taps;
    taps=0;
    react(n);
  }
}
void setup() {
  Serial.begin(115200);
  pinMode(TOUCH,INPUT);
  storageReady = prefs.begin("robopet",false);
  petName=safeName(prefs.getString("name","LUMI"));
  ew=prefs.getInt("w",38);
  eh=prefs.getInt("h",42);
  er=prefs.getInt("r",12);
  gap=prefs.getInt("g",12);
  faceMood=constrain(prefs.getInt("mood",0),0,2);
  autoBlink=prefs.getBool("blink",true);
  wandering=prefs.getBool("idle",true);
  Wire.begin(SDA_PIN,SCL_PIN);
  if(!display.begin(OLED_ADDRESS,true)) {
    Serial.println("OLED not found");
    while(true)delay(100);
  }
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(25,18);
  display.print("LUMI KEYCHAIN");
  display.setCursor(max(0,(128-int(petName.length())*6)/2),36);
  display.print(petName);
  display.display();
  delay(650);
  eyes.begin(128,64,40);
  applyShape();
  eyes.setCuriosity(ON);
  eyes.open();
  react(1);
  configureServer();
  startWifi();
  Serial.println("LUMI / 12345678 / http://192.168.4.1");
  lastActivity=millis();
}
// Heart eyes are drawn only during the hug reaction. RoboEyes owns all other frames.
void drawHeart(int x,int y,int r) {
  int d=max(1,r/2);
  display.fillCircle(x-d,y-d,r,SH110X_WHITE);
  display.fillCircle(x+d,y-d,r,SH110X_WHITE);
  display.fillTriangle(x-d-r,y-d,x+d+r,y-d,x,y+r*2,SH110X_WHITE);
}
void updateHearts(uint32_t now) {
  if(now-lastHeartFrame<HEART_FRAME_MS)return;
  lastHeartFrame=now;
  uint32_t elapsed=now-reactionStart;
  float t=elapsed/1000.0f;
  float pulse=0.90f+0.10f*cosf(t*6.2831853f*1.8f);
  int base=max(3,min(12,min(ew/3,eh/3)));
  int r=max(2,int(base*pulse+0.5f));
  int offset=(ew+gap)/2;
  display.clearDisplay();
  drawHeart(64-offset,28,r);
  drawHeart(64+offset,28,r);
  // Tiny smile under the heart eyes.
  display.drawCircleHelper(64,51,5,4|8,SH110X_WHITE);
  display.display();
}
void loop() {
  touchUpdate();
  uint32_t now=millis();
  if(reacting&&now-reactionStart>=reactionDuration) {
    reacting=false;
    heartMode=false;
    applyPersonality();
  }
  if(!asleep&&!stableTouch&&!taps&&!reacting&&now-lastActivity>=SLEEP_AFTER) {
    asleep=true;
    eyes.setIdleMode(OFF);
    eyes.setAutoblinker(OFF);
    eyes.setPosition(DEFAULT);
    eyes.setMood(TIRED);
    eyes.close();
  }
  if(heartMode)updateHearts(now);
  else eyes.update();
  if(wifiOn)server.handleClient();
  delay(1);
}
