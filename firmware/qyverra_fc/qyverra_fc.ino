// ================== Qyverra FC v3 — WebSocket Flight Controller ==================
// Props-in config: FL=CCW, FR=CW, RR=CCW, RL=CW
// Requires: WebSockets library by Markus Sattler
//   Install: Arduino IDE → Manage Libraries → search "WebSockets"
//
// IMPORTANT: config.h must have:
//   #define IMU_ROTATION      0
//   #define PIN_MOTOR_FL      1
//   #define PIN_MOTOR_FR      10
//   #define PIN_MOTOR_RR      3
//   #define PIN_MOTOR_RL      2

#include "config.h"
#include "imu.h"
#include "pid.h"
#include "motors.h"

#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <esp_task_wdt.h>

// Forward declarations (defined later in this file)
uint8_t clampMotor(float v);
uint8_t clampMotorIdle(float v);
void wsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length);
void sendTelemetry();
void flightTask(void *param);
void readBattery();
void rgbSet(uint8_t r, uint8_t g, uint8_t b);
void rgbBlinkFor(uint32_t duration_ms, uint8_t r, uint8_t g, uint8_t b);

// Debug logging macro — compiles to nothing when DEBUG_LOG == 0.
#if DEBUG_LOG
  #define DLOG(...)  Serial.printf(__VA_ARGS__)
#else
  #define DLOG(...)  do{}while(0)
#endif

// ================= WiFi =================
// Credentials come from config.h (WIFI_SSID / WIFI_PASS) so there is a
// single source of truth.
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASS;

WebServer server(80);
WebSocketsServer ws(81);

// ================= Objects =================
MPU6050 imu;
Motors motors;

PID pid_roll_rate, pid_pitch_rate, pid_yaw_rate;
PID pid_roll_angle, pid_pitch_angle;

// ================= Flight Modes =================
enum FlightMode { MODE_RATE = 0, MODE_STABILIZE = 1 };

// ================= Shared State =================
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

struct CtrlState {
  float roll = 0;
  float pitch = 0;
  float yaw = 0;
  float throttle = 0;
  bool armed = false;
  FlightMode mode = MODE_STABILIZE;
};

CtrlState ctrl;

// Timestamp (ms) of the last binary control packet — used for failsafe.
// volatile + accessed under mux where it matters.
volatile uint32_t lastCtrlMs = 0;

// ================= PID Gains =================
struct PIDGains {
  float rate_roll_p = 1.5, rate_roll_i = 0.5, rate_roll_d = 0.04;
  float rate_pitch_p = 1.5, rate_pitch_i = 0.5, rate_pitch_d = 0.04;
  float rate_yaw_p = 1.0, rate_yaw_i = 0.3, rate_yaw_d = 0.02;
  float angle_roll_p = 4.0, angle_roll_i = 0.02, angle_roll_d = 0.1;
  float angle_pitch_p = 4.0, angle_pitch_i = 0.02, angle_pitch_d = 0.1;
  float rate_max = 200;
  float angle_max = 30;
};

PIDGains gains;

// ================= Telemetry =================
uint32_t loopCount = 0;
uint32_t lastHzCalc = 0;
uint32_t measuredHz = 0;

// ================= Battery =================
// Smoothed pack voltage (volts). Read on core 0 in loop(); the flight
// task never touches it, so no lock needed.
volatile float vbat = 0.0f;

void readBattery() {
  // analogReadMilliVolts uses the chip's eFuse ADC calibration, which is
  // far more accurate than raw analogRead near the rails.
  float v_pin = analogReadMilliVolts(PIN_BAT_SENSE) / 1000.0f;
  float v = v_pin * BAT_DIVIDER * BAT_CAL_SCALE;
  if (vbat <= 0.0f) vbat = v;                 // seed on first sample
  else vbat = vbat + BAT_FILTER_A * (v - vbat);  // EMA low-pass
}

// ================= Web UI =================
const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<title>Qyverra FC</title>
<style>
*{margin:0;padding:0;box-sizing:border-box;-webkit-tap-highlight-color:transparent}
:root{
  --bg:#ffffff; --panel:#ffffff; --line:#e6e8eb; --line2:#f0f2f4;
  --ink:#0d1117; --ink2:#5b6470; --ink3:#9aa3ad;
  --accent:#1763ff; --ok:#1faa59; --warn:#e5484d; --idle:#c2c8d0;
}
html,body{width:100%;height:100%;background:var(--bg);color:var(--ink);
  font-family:-apple-system,BlinkMacSystemFont,'Segoe UI','Helvetica Neue',Arial,sans-serif;
  overflow:hidden;touch-action:none;-webkit-user-select:none;user-select:none;
  position:fixed;inset:0;overscroll-behavior:none}
.app{display:flex;flex-direction:column;height:100%;width:100%}

/* ---------- Top bar ---------- */
.bar{display:flex;align-items:center;justify-content:space-between;
  padding:calc(8px + env(safe-area-inset-top)) 16px 8px;border-bottom:1px solid var(--line);flex-shrink:0}
.brand{display:flex;align-items:center;gap:9px}
.mark{width:26px;height:26px;border-radius:7px;border:1.5px solid var(--ink);
  display:flex;align-items:center;justify-content:center}
.mark svg{width:15px;height:15px}
.brand h1{font-size:15px;font-weight:650;letter-spacing:-0.2px}
.status{display:flex;align-items:center;gap:7px}
.pill{font-size:10px;font-weight:700;letter-spacing:0.4px;padding:4px 9px;border-radius:6px;
  background:var(--line2);color:var(--ink2)}
.pill.mode{cursor:pointer}
.pill.arm.on{background:#fdecec;color:var(--warn)}
.dot{width:9px;height:9px;border-radius:50%;background:var(--idle);transition:background .2s}
.dot.ok{background:var(--ok)} .dot.err{background:var(--warn)}

/* ---------- Tabs ---------- */
.tabs{display:flex;border-bottom:1px solid var(--line);flex-shrink:0}
.tab{flex:1;padding:10px 0 9px;text-align:center;font-size:12px;font-weight:600;
  color:var(--ink3);border-bottom:2px solid transparent;cursor:pointer}
.tab.active{color:var(--accent);border-bottom-color:var(--accent)}

.page{display:none;flex:1;flex-direction:column;min-height:0}
.page.active{display:flex}

/* ---------- Telemetry strip ---------- */
.telem{display:grid;grid-template-columns:repeat(6,1fr);border-bottom:1px solid var(--line);flex-shrink:0}
.tcell{display:flex;flex-direction:column;align-items:center;gap:1px;padding:6px 0;
  border-right:1px solid var(--line2)}
.tcell:last-child{border-right:none}
.tk{font-size:8px;font-weight:700;color:var(--ink3);letter-spacing:0.5px;text-transform:uppercase}
.tv{font-size:14px;font-weight:700;font-variant-numeric:tabular-nums}

/* ---------- Fly area ---------- */
.fly{flex:1;display:flex;align-items:stretch;justify-content:space-between;
  gap:10px;padding:12px;min-height:0}
.zone{flex:1 1 0;display:flex;flex-direction:column;align-items:center;gap:6px;min-width:0;min-height:0}
.pad-wrap{position:relative;flex:1;width:100%;display:flex;align-items:center;justify-content:center;min-height:0}
canvas{display:block;touch-action:none}
.zlabel{font-size:10px;font-weight:600;color:var(--ink3);letter-spacing:0.3px;flex-shrink:0}
.center-col{flex:0 0 86px;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:8px}
.adi-wrap{width:84px;height:84px}
.adi-wrap canvas{width:84px;height:84px}

/* ---------- Buttons ---------- */
.controls{display:flex;gap:10px;padding:0 12px calc(12px + env(safe-area-inset-bottom));flex-shrink:0}
.btn{flex:1;padding:14px 0;border:none;border-radius:11px;font:inherit;font-size:15px;
  font-weight:650;cursor:pointer;transition:transform .07s,opacity .07s;color:#fff}
.btn:active{transform:scale(.975);opacity:.9}
.btn-arm{background:var(--ok)}
.btn-dis{background:var(--warn)}

/* ---------- Tune ---------- */
.tune{overflow-y:auto;-webkit-overflow-scrolling:touch;padding:12px 14px calc(20px + env(safe-area-inset-bottom))}
.card{border:1px solid var(--line);border-radius:12px;padding:12px 14px;margin-bottom:12px}
.card h3{font-size:12px;font-weight:700;color:var(--ink);margin-bottom:10px;letter-spacing:-0.1px}
.row{display:flex;align-items:center;gap:10px;margin-bottom:9px}
.row:last-child{margin-bottom:0}
.rk{font-size:11px;font-weight:600;color:var(--ink2);width:34px;text-align:right;flex-shrink:0}
.sld{flex:1;-webkit-appearance:none;appearance:none;height:3px;border-radius:2px;background:var(--line);outline:none}
.sld::-webkit-slider-thumb{-webkit-appearance:none;width:22px;height:22px;border-radius:50%;
  background:#fff;border:1.5px solid var(--accent);box-shadow:0 1px 3px rgba(0,0,0,.15);cursor:pointer}
.sld::-moz-range-thumb{width:22px;height:22px;border-radius:50%;background:#fff;
  border:1.5px solid var(--accent);cursor:pointer}
.rv{font-size:11px;font-weight:700;font-variant-numeric:tabular-nums;width:46px;text-align:right;flex-shrink:0}
.tbtn{width:100%;padding:13px;border:none;border-radius:11px;font:inherit;font-size:14px;font-weight:650;cursor:pointer}
.tbtn.apply{background:var(--accent);color:#fff;margin-top:4px}
.tbtn.reset{background:#fff;color:var(--ink2);border:1px solid var(--line);margin-top:8px}

/* landscape: hide telemetry strip, tighten */
@media(orientation:landscape){
  .telem{display:none}
  .fly{padding:8px 14px}
  .center-col{flex-basis:96px}
  .adi-wrap{width:92px;height:92px}.adi-wrap canvas{width:92px;height:92px}
  .controls{padding:0 14px calc(8px + env(safe-area-inset-bottom))}
  .btn{padding:11px 0;font-size:14px}
  .bar{padding:calc(5px + env(safe-area-inset-top)) 14px 5px}
}
@media(max-height:430px){.bar h1{font-size:14px}.btn{padding:9px 0}}
</style>
</head>
<body>
<div class="app">
  <div class="bar">
    <div class="brand">
      <div class="mark"><svg viewBox="0 0 18 18" fill="none">
        <path d="M9 1.5L15.5 5v8L9 16.5 2.5 13V5L9 1.5z" stroke="currentColor" stroke-width="1.4"/>
        <circle cx="9" cy="9" r="2.3" fill="currentColor"/></svg></div>
      <h1>Qyverra</h1>
    </div>
    <div class="status">
      <div class="pill mode" id="modePill">STAB</div>
      <div class="pill arm" id="armPill">DISARMED</div>
      <div class="dot" id="dot" title="link"></div>
    </div>
  </div>

  <div class="tabs">
    <div class="tab active" data-pg="fly">Fly</div>
    <div class="tab" data-pg="tune">Tune</div>
  </div>

  <!-- FLY -->
  <div class="page active" id="pg-fly">
    <div class="telem">
      <div class="tcell"><div class="tk">Roll</div><div class="tv" id="tR">0.0</div></div>
      <div class="tcell"><div class="tk">Pitch</div><div class="tv" id="tP">0.0</div></div>
      <div class="tcell"><div class="tk">Yaw</div><div class="tv" id="tY">0.0</div></div>
      <div class="tcell"><div class="tk">Thr</div><div class="tv" id="tT">0%</div></div>
      <div class="tcell"><div class="tk">Loop</div><div class="tv" id="tHz">0</div></div>
      <div class="tcell"><div class="tk">Batt</div><div class="tv" id="tV">--</div></div>
    </div>

    <div class="fly">
      <div class="zone">
        <div class="pad-wrap"><canvas id="jL"></canvas></div>
        <div class="zlabel">THROTTLE / YAW</div>
      </div>
      <div class="center-col">
        <div class="adi-wrap"><canvas id="adi" width="168" height="168"></canvas></div>
      </div>
      <div class="zone">
        <div class="pad-wrap"><canvas id="jR"></canvas></div>
        <div class="zlabel">ROLL / PITCH</div>
      </div>
    </div>

    <div class="controls">
      <button class="btn btn-arm" id="armBtn">ARM</button>
      <button class="btn btn-dis" id="disBtn">DISARM</button>
    </div>
    <div id="dbg" style="font-size:10px;color:var(--ink3);text-align:center;padding:2px 12px calc(6px + env(safe-area-inset-bottom));font-variant-numeric:tabular-nums;min-height:14px"></div>
  </div>

  <!-- TUNE -->
  <div class="page tune" id="pg-tune">
    <div class="card"><h3>Rate PID — Roll</h3>
      <div class="row"><span class="rk">P</span><input class="sld" type="range" min="0" max="5" step="0.1" value="1.5" id="rrp"><span class="rv" id="rrpv">1.5</span></div>
      <div class="row"><span class="rk">I</span><input class="sld" type="range" min="0" max="2" step="0.05" value="0.5" id="rri"><span class="rv" id="rriv">0.50</span></div>
      <div class="row"><span class="rk">D</span><input class="sld" type="range" min="0" max="0.2" step="0.005" value="0.04" id="rrd"><span class="rv" id="rrdv">0.040</span></div>
    </div>
    <div class="card"><h3>Rate PID — Pitch</h3>
      <div class="row"><span class="rk">P</span><input class="sld" type="range" min="0" max="5" step="0.1" value="1.5" id="rpp"><span class="rv" id="rppv">1.5</span></div>
      <div class="row"><span class="rk">I</span><input class="sld" type="range" min="0" max="2" step="0.05" value="0.5" id="rpi"><span class="rv" id="rpiv">0.50</span></div>
      <div class="row"><span class="rk">D</span><input class="sld" type="range" min="0" max="0.2" step="0.005" value="0.04" id="rpd"><span class="rv" id="rpdv">0.040</span></div>
    </div>
    <div class="card"><h3>Rate PID — Yaw</h3>
      <div class="row"><span class="rk">P</span><input class="sld" type="range" min="0" max="5" step="0.1" value="1.0" id="ryp"><span class="rv" id="rypv">1.0</span></div>
      <div class="row"><span class="rk">I</span><input class="sld" type="range" min="0" max="2" step="0.05" value="0.3" id="ryi"><span class="rv" id="ryiv">0.30</span></div>
      <div class="row"><span class="rk">D</span><input class="sld" type="range" min="0" max="0.2" step="0.005" value="0.02" id="ryd"><span class="rv" id="rydv">0.020</span></div>
    </div>
    <div class="card"><h3>Angle PID — Roll</h3>
      <div class="row"><span class="rk">P</span><input class="sld" type="range" min="0" max="10" step="0.1" value="4.0" id="arp"><span class="rv" id="arpv">4.0</span></div>
      <div class="row"><span class="rk">I</span><input class="sld" type="range" min="0" max="0.2" step="0.005" value="0.02" id="ari"><span class="rv" id="ariv">0.020</span></div>
      <div class="row"><span class="rk">D</span><input class="sld" type="range" min="0" max="1" step="0.01" value="0.1" id="ard"><span class="rv" id="ardv">0.10</span></div>
    </div>
    <div class="card"><h3>Angle PID — Pitch</h3>
      <div class="row"><span class="rk">P</span><input class="sld" type="range" min="0" max="10" step="0.1" value="4.0" id="app2"><span class="rv" id="appv">4.0</span></div>
      <div class="row"><span class="rk">I</span><input class="sld" type="range" min="0" max="0.2" step="0.005" value="0.02" id="api"><span class="rv" id="apiv">0.020</span></div>
      <div class="row"><span class="rk">D</span><input class="sld" type="range" min="0" max="1" step="0.01" value="0.1" id="apd"><span class="rv" id="apdv">0.10</span></div>
    </div>
    <div class="card"><h3>Limits</h3>
      <div class="row"><span class="rk" style="width:46px">Rate</span><input class="sld" type="range" min="50" max="500" step="10" value="200" id="rmax"><span class="rv" id="rmaxv">200</span></div>
      <div class="row"><span class="rk" style="width:46px">Angle</span><input class="sld" type="range" min="10" max="60" step="1" value="30" id="amax"><span class="rv" id="amaxv">30</span></div>
    </div>
    <button class="tbtn apply" id="applyBtn">Apply to Flight Controller</button>
    <button class="tbtn reset" id="resetBtn">Reset Defaults</button>
  </div>
</div>

<script>
(function(){'use strict';
var $=function(id){return document.getElementById(id)};

/* ---------- Tabs ---------- */
var tabs=document.querySelectorAll('.tab');
tabs.forEach(function(t){t.addEventListener('click',function(){
  tabs.forEach(function(x){x.classList.remove('active')});
  document.querySelectorAll('.page').forEach(function(p){p.classList.remove('active')});
  t.classList.add('active');$('pg-'+t.dataset.pg).classList.add('active');
  setTimeout(resizeAll,30);
})});

/* ---------- State ---------- */
var ws=null,wsOk=false,armed=false,mode=1,battV=0,lowv=false,lastRx=0;
var dot=$('dot'),armPill=$('armPill'),modePill=$('modePill'),armBtn=$('armBtn');

/* ---------- WebSocket ---------- */
function connect(){
  try{
    ws=new WebSocket('ws://'+location.hostname+':81/');
  }catch(e){dot.className='dot err';setTimeout(connect,1000);return}
  ws.binaryType='arraybuffer';
  ws.onopen=function(){wsOk=true;dot.className='dot ok'};
  ws.onclose=function(){wsOk=false;dot.className='dot err';setArmed(false);setTimeout(connect,1000)};
  ws.onerror=function(){try{ws.close()}catch(e){}};
  ws.onmessage=function(e){
    if(typeof e.data!=='string')return;
    var d;try{d=JSON.parse(e.data)}catch(ex){return}
    if(d.t!=='telem')return;
    lastRx=Date.now();wsOk=true;rxCount++;dot.className='dot ok';
    $('tR').textContent=(+d.r).toFixed(1);
    $('tP').textContent=(+d.p).toFixed(1);
    $('tY').textContent=(+d.y).toFixed(1);
    $('tT').textContent=Math.round(thr*100)+'%';
    $('tHz').textContent=d.hz;
    battV=+d.v;lowv=!!d.lowv;
    var tv=$('tV');tv.textContent=isFinite(battV)?battV.toFixed(2)+'V':'--';
    tv.style.color=lowv?'var(--warn)':'';
    // trust FC arm state if provided
    if(typeof d.a!=='undefined'){var fa=!!d.a;if(fa!==armed){dbg('FC reports '+(fa?'ARMED':'DISARMED'));}setArmed(fa,true);}
    if(typeof d.m!=='undefined')setMode(d.m,true);
    drawADI(+d.r,+d.p);
  };
}

/* ---------- Control stream (50 Hz) — text frames (robust) ---------- */
var thr=0,yaw=0,roll=0,pitch=0;
setInterval(function(){
  if(!ws||ws.readyState!==1||!sL||!sR)return;
  thr=sL.throttle(); yaw=sL.vX(); roll=sR.vX(); pitch=sR.vY();
  var msg='{"c":['+Math.round(thr*1000)+','+Math.round(yaw*1000)+','
          +Math.round(roll*1000)+','+Math.round(pitch*1000)+']}';
  try{ws.send(msg)}catch(e){}
},20);

/* ---------- Buttons ---------- */
var dbgEl=$('dbg');
function dbg(msg){console.log('[UI]',msg);if(dbgEl)dbgEl.textContent=msg}
function wsStateName(){if(!ws)return'no-socket';return['CONNECTING','OPEN','CLOSING','CLOSED'][ws.readyState]||('?'+ws.readyState)}
var rxCount=0;
armBtn.addEventListener('click',function(){
  // Always try to send; report exactly why if it can't, so we can diagnose.
  var st=wsStateName();
  if(ws&&ws.readyState===1){
    try{ws.send(JSON.stringify({cmd:'arm'}));dbg('ARM sent ('+st+', rx='+rxCount+')');}
    catch(e){dbg('ARM send threw: '+e.message);}
  }else{
    dbg('cannot arm: socket='+st+'  wsOk='+wsOk+'  rx='+rxCount);
    flash(armBtn);
  }
});
$('disBtn').addEventListener('click',function(){
  if(wsOk){ws.send(JSON.stringify({cmd:'disarm'}));dbg('DISARM sent')}
  setArmed(false);
});
modePill.addEventListener('click',function(){
  var nm=mode===0?1:0;if(wsOk)ws.send(JSON.stringify({cmd:'mode',val:nm}));setMode(nm);
});
function flash(el){el.animate([{background:'#b9bec6'},{background:''}],{duration:300})}
function setArmed(a,fromFC){armed=a;
  armPill.textContent=a?'ARMED':'DISARMED';armPill.className='pill arm'+(a?' on':'');
}
function setMode(m){mode=m;var s=m===0?'RATE':'STAB';modePill.textContent=s}

/* ---------- ADI (attitude indicator) ---------- */
var adi=$('adi'),ax=adi.getContext('2d');
function drawADI(roll,pitch){
  var W=168,cx=84,cy=84,r=78;
  ax.clearRect(0,0,W,W);ax.save();
  ax.beginPath();ax.arc(cx,cy,r,0,7);ax.clip();
  ax.translate(cx,cy);ax.rotate(-roll*Math.PI/180);
  var pp=pitch*1.7;
  ax.fillStyle='#5b8dd6';ax.fillRect(-120,-120+pp,240,120);   // sky
  ax.fillStyle='#b9824a';ax.fillRect(-120,pp,240,120);        // ground
  ax.strokeStyle='#fff';ax.lineWidth=2;ax.beginPath();ax.moveTo(-120,pp);ax.lineTo(120,pp);ax.stroke();
  // pitch ladder
  ax.strokeStyle='rgba(255,255,255,.7)';ax.lineWidth=1.5;
  for(var p=-30;p<=30;p+=10){if(p===0)continue;var yy=pp - p*1.7;
    ax.beginPath();ax.moveTo(-16,yy);ax.lineTo(16,yy);ax.stroke();}
  ax.restore();
  // bezel
  ax.beginPath();ax.arc(cx,cy,r,0,7);ax.strokeStyle='#d0d4da';ax.lineWidth=3;ax.stroke();
  // fixed aircraft reference
  ax.strokeStyle='#e8a33d';ax.lineWidth=3;ax.beginPath();
  ax.moveTo(cx-22,cy);ax.lineTo(cx-7,cy);ax.moveTo(cx+7,cy);ax.lineTo(cx+22,cy);
  ax.moveTo(cx,cy-4);ax.lineTo(cx,cy+4);ax.stroke();
  ax.fillStyle='#e8a33d';ax.beginPath();ax.arc(cx,cy,2.4,0,7);ax.fill();
}
drawADI(0,0);

/* ---------- PID sliders ---------- */
var ids=['rrp','rri','rrd','rpp','rpi','rpd','ryp','ryi','ryd','arp','ari','ard','app2','api','apd','rmax','amax'];
function fmt(v){return v<1?v.toFixed(3):v<10?v.toFixed(1):v.toFixed(0)}
ids.forEach(function(id){var el=$(id),ve=$(id.replace('app2','app')+'v');
  el.addEventListener('input',function(){ve.textContent=fmt(parseFloat(el.value))})});
$('applyBtn').addEventListener('click',function(){
  if(!wsOk)return;
  var g=function(id){return +$(id).value};
  ws.send(JSON.stringify({cmd:'pid',
    rrp:g('rrp'),rri:g('rri'),rrd:g('rrd'),
    rpp:g('rpp'),rpi:g('rpi'),rpd:g('rpd'),
    ryp:g('ryp'),ryi:g('ryi'),ryd:g('ryd'),
    arp:g('arp'),ari:g('ari'),ard:g('ard'),
    app:g('app2'),api:g('api'),apd:g('apd'),
    rmax:g('rmax'),amax:g('amax')}));
  flash($('applyBtn'));
});
$('resetBtn').addEventListener('click',function(){
  var def={rrp:1.5,rri:0.5,rrd:0.04,rpp:1.5,rpi:0.5,rpd:0.04,ryp:1.0,ryi:0.3,ryd:0.02,
    arp:4.0,ari:0.02,ard:0.1,app2:4.0,api:0.02,apd:0.1,rmax:200,amax:30};
  for(var k in def){var el=$(k);if(el){el.value=def[k];el.dispatchEvent(new Event('input'))}}
});

/* ---------- Joystick ---------- */
function Stick(canvas,opts){
  this.el=canvas;this.ctx=canvas.getContext('2d');
  this.springX=opts.springX!==false;this.springY=opts.springY!==false;
  this.invertY=!!opts.invertY;this.dz=opts.deadzone||0.04;
  this.x=0;this.y=this.springY?0:1;this.tx=this.x;this.ty=this.y;
  this.active=false;this.tid=null;this.sz=120;this.kr=30;this.dpr=1;
  var self=this;
  canvas.addEventListener('touchstart',function(e){e.preventDefault();
    if(self.active)return;var t=e.changedTouches[0];self.tid=t.identifier;self.active=true;
    self._in(t.clientX,t.clientY)},{passive:false});
  window.addEventListener('touchmove',function(e){if(!self.active)return;
    for(var i=0;i<e.changedTouches.length;i++){if(e.changedTouches[i].identifier===self.tid){
      e.preventDefault();self._in(e.changedTouches[i].clientX,e.changedTouches[i].clientY);return}}},{passive:false});
  var rel=function(e){if(!self.active)return;
    for(var i=0;i<e.changedTouches.length;i++){if(e.changedTouches[i].identifier===self.tid){self._up();return}}};
  window.addEventListener('touchend',rel,{passive:false});
  window.addEventListener('touchcancel',rel,{passive:false});
  canvas.addEventListener('mousedown',function(e){self.active=true;self._in(e.clientX,e.clientY)});
  window.addEventListener('mousemove',function(e){if(self.active)self._in(e.clientX,e.clientY)});
  window.addEventListener('mouseup',function(){if(self.active)self._up()});
  this.resize();
  (function loop(){
    self.x+=(self.tx-self.x)*0.35;self.y+=(self.ty-self.y)*0.35;
    if(Math.abs(self.x-self.tx)<0.001)self.x=self.tx;
    if(Math.abs(self.y-self.ty)<0.001)self.y=self.ty;
    self.draw();requestAnimationFrame(loop);
  })();
}
Stick.prototype.resize=function(){
  var box=this.el.parentElement;
  var dim=Math.min(box.clientWidth,box.clientHeight);
  dim=Math.max(Math.floor(dim),120);
  this.sz=dim/2;this.kr=Math.max(this.sz*0.26,22);this.dpr=window.devicePixelRatio||1;
  this.el.style.width=dim+'px';this.el.style.height=dim+'px';
  this.el.width=Math.round(dim*this.dpr);this.el.height=Math.round(dim*this.dpr);
};
Stick.prototype._in=function(cx,cy){
  var r=this.el.getBoundingClientRect();var rad=this.sz-this.kr;
  var nx=(cx-r.left-r.width/2)/rad;var ny=(cy-r.top-r.height/2)/rad;
  var d=Math.sqrt(nx*nx+ny*ny);if(d>1){nx/=d;ny/=d}
  this.tx=nx;this.ty=ny;
};
Stick.prototype._up=function(){this.active=false;this.tid=null;
  if(this.springX)this.tx=0;if(this.springY)this.ty=0};
Stick.prototype.draw=function(){
  var ctx=this.ctx,s=this.sz,kr=this.kr,d=this.dpr;
  var w=this.el.width,h=this.el.height,cx=w/2,cy=h/2;
  var R=(s-3)*d,travel=(s-kr)*d;
  ctx.clearRect(0,0,w,h);
  // base
  ctx.beginPath();ctx.arc(cx,cy,R,0,7);ctx.fillStyle='#f5f6f8';ctx.fill();
  ctx.strokeStyle='#e0e3e8';ctx.lineWidth=1.5*d;ctx.stroke();
  // crosshair
  ctx.strokeStyle='#e9ebef';ctx.lineWidth=1*d;
  ctx.beginPath();ctx.moveTo(cx-R+10*d,cy);ctx.lineTo(cx+R-10*d,cy);
  ctx.moveTo(cx,cy-R+10*d);ctx.lineTo(cx,cy+R-10*d);ctx.stroke();
  ctx.beginPath();ctx.arc(cx,cy,R*0.5,0,7);ctx.stroke();
  // knob position
  var kx=cx+this.x*travel,ky=cy+this.y*travel;
  if(this.active){ctx.beginPath();ctx.moveTo(cx,cy);ctx.lineTo(kx,ky);
    ctx.strokeStyle='#cfd4db';ctx.lineWidth=1.5*d;ctx.setLineDash([3*d,3*d]);ctx.stroke();ctx.setLineDash([])}
  // shadow + knob
  ctx.beginPath();ctx.arc(kx,ky+1.5*d,kr*d,0,7);ctx.fillStyle='rgba(13,17,23,.08)';ctx.fill();
  ctx.beginPath();ctx.arc(kx,ky,kr*d,0,7);
  ctx.fillStyle=this.active?'#1763ff':'#ffffff';ctx.fill();
  ctx.lineWidth=1.5*d;ctx.strokeStyle=this.active?'#1763ff':'#c8cdd4';ctx.stroke();
  // inner dot
  ctx.beginPath();ctx.arc(kx,ky,kr*0.3*d,0,7);
  ctx.fillStyle=this.active?'rgba(255,255,255,.85)':'#dde1e6';ctx.fill();
};
// Axis accessors (deadzone applied). vY honors invertY.
Stick.prototype.vX=function(){var v=this.x;return Math.abs(v)<this.dz?0:+v.toFixed(3)};
Stick.prototype.vY=function(){var v=this.invertY?-this.y:this.y;return Math.abs(v)<this.dz?0:+v.toFixed(3)};
// Throttle: screen y is +1 at bottom (rest=idle), -1 at top (full).
// Maps to 0..1. Small bottom deadzone so resting reads exactly 0.
Stick.prototype.throttle=function(){var t=(1-this.y)/2;if(t<this.dz)t=0;return +t.toFixed(3)};

var sL=new Stick($('jL'),{springX:true,springY:false,invertY:false,deadzone:0.04});
var sR=new Stick($('jR'),{springX:true,springY:true,invertY:true,deadzone:0.04});
function resizeAll(){if(sL)sL.resize();if(sR)sR.resize()}
window.addEventListener('resize',resizeAll);
window.addEventListener('orientationchange',function(){setTimeout(resizeAll,200)});

connect();  // start link after UI is fully built
})();
</script>
</body>
</html>
)rawliteral";

// ================= WebSocket Handler =================
void wsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      Serial.printf("[WS] Client %u connected (total %u)\n", num, ws.connectedClients());
      break;

    case WStype_DISCONNECTED:
      Serial.printf("[WS] Client %u disconnected (total %u)\n", num, ws.connectedClients());
      portENTER_CRITICAL(&mux);
      ctrl.armed = false;
      ctrl.throttle = 0;
      ctrl.roll = 0;
      ctrl.pitch = 0;
      ctrl.yaw = 0;
      portEXIT_CRITICAL(&mux);
      // Do NOT touch the LEDC peripheral from core 0 — the flight task
      // (core 1) sees armed=false next loop and stops the motors safely.
      break;

    case WStype_BIN:
      if (length == 8) {
        int16_t *vals = (int16_t *)payload;
        portENTER_CRITICAL(&mux);
        ctrl.throttle = constrain(vals[0] / 1000.0f, 0.0f, 1.0f);
        ctrl.yaw      = constrain(vals[1] / 1000.0f, -1.0f, 1.0f);
        ctrl.roll     = constrain(vals[2] / 1000.0f, -1.0f, 1.0f);
        ctrl.pitch    = constrain(vals[3] / 1000.0f, -1.0f, 1.0f);  // no invert
        portEXIT_CRITICAL(&mux);
        lastCtrlMs = millis();
#if DEBUG_LOG
        // Throttle-rate the binary log to ~1 Hz so it doesn't flood serial.
        static uint32_t lastBinLog = 0;
        if (millis() - lastBinLog >= 1000) {
          lastBinLog = millis();
          DLOG("[BIN] thr=%d yaw=%d roll=%d pitch=%d\n",
               vals[0], vals[1], vals[2], vals[3]);
        }
#endif
      } else {
        DLOG("[BIN] bad length %u (expected 8)\n", (unsigned)length);
      }
      break;

    case WStype_TEXT: {
      // payload is not guaranteed NUL-terminated — bound by length.
      String msg;
      msg.reserve(length + 1);
      for (size_t i = 0; i < length; i++) msg += (char)payload[i];

      // ---- Control frame: {"c":[thr,yaw,roll,pitch]} values x1000 ----
      // Text-based control stream (robust across browsers vs binary frames).
      int ci = msg.indexOf("\"c\":[");
      if (ci >= 0) {
        ci += 5;
        int v[4] = {0, 0, 0, 0};
        for (int k = 0; k < 4; k++) {
          v[k] = msg.substring(ci).toInt();
          int comma = msg.indexOf(',', ci);
          if (comma < 0) break;
          ci = comma + 1;
        }
        portENTER_CRITICAL(&mux);
        ctrl.throttle = constrain(v[0] / 1000.0f, 0.0f, 1.0f);
        ctrl.yaw      = constrain(v[1] / 1000.0f, -1.0f, 1.0f);
        ctrl.roll     = constrain(v[2] / 1000.0f, -1.0f, 1.0f);
        ctrl.pitch    = constrain(v[3] / 1000.0f, -1.0f, 1.0f);
        portEXIT_CRITICAL(&mux);
        lastCtrlMs = millis();
#if DEBUG_LOG
        static uint32_t lastCLog = 0;
        if (millis() - lastCLog >= 1000) {
          lastCLog = millis();
          DLOG("[CTRL] thr=%d yaw=%d roll=%d pitch=%d\n", v[0], v[1], v[2], v[3]);
        }
#endif
        break;  // handled; not a command
      }

      DLOG("[WS] TEXT (%u): %s\n", (unsigned)length, msg.c_str());
      if (msg.indexOf("\"cmd\":\"arm\"") >= 0) {
        // Safety: refuse to arm unless throttle is near zero AND the pack
        // is above the minimum arm voltage.
        portENTER_CRITICAL(&mux);
        float thr = ctrl.throttle;
        portEXIT_CRITICAL(&mux);
        bool battOk = (BAT_MIN_ARM_V <= 0.0f) || (vbat >= BAT_MIN_ARM_V);
        bool thrLow = (thr * 1000.0f) <= ARM_THROTTLE_MAX;
        bool ok = thrLow && battOk;
        DLOG("[ARM] request: thr=%.3f (%.0f<=%d? %s)  vbat=%.2f (>=%.2f? %s)  -> %s\n",
             thr, thr * 1000.0f, ARM_THROTTLE_MAX, thrLow ? "yes" : "NO",
             vbat, (float)BAT_MIN_ARM_V, battOk ? "yes" : "NO",
             ok ? "ARM" : "REJECT");
        if (ok) {
          portENTER_CRITICAL(&mux);
          ctrl.armed = true;
          portEXIT_CRITICAL(&mux);
        }
        lastCtrlMs = millis();  // avoid instant failsafe on arm
        if (ok)            Serial.println("[CMD] Armed");
        else if (!thrLow)  Serial.printf("[CMD] Arm REJECTED - throttle not low (%.0f)\n", thr * 1000.0f);
        else               Serial.printf("[CMD] Arm REJECTED - battery low (%.2fV < %.2fV)\n", vbat, (float)BAT_MIN_ARM_V);
      }
      else if (msg.indexOf("\"cmd\":\"disarm\"") >= 0) {
        portENTER_CRITICAL(&mux);
        ctrl.armed = false;
        ctrl.throttle = 0;
        ctrl.roll = 0;
        ctrl.pitch = 0;
        ctrl.yaw = 0;
        portEXIT_CRITICAL(&mux);
        // flight task stops motors on core 1
        Serial.println("[CMD] Disarmed");
      }
      else if (msg.indexOf("\"cmd\":\"mode\"") >= 0) {
        int modeVal = msg.indexOf("\"val\":0") >= 0 ? 0 : 1;
        portENTER_CRITICAL(&mux);
        ctrl.mode = (FlightMode)modeVal;
        portEXIT_CRITICAL(&mux);
        Serial.printf("[CMD] Mode: %s\n", modeVal == 0 ? "RATE" : "STAB");
      }
      else if (msg.indexOf("\"cmd\":\"pid\"") >= 0) {
        // Returns the parsed value, or `fallback` if the key is absent,
        // so a garbled/partial packet never injects a -1 gain.
        auto getF = [&](const char *key, float fallback) -> float {
          int idx = msg.indexOf(key);
          if (idx < 0) return fallback;
          idx = msg.indexOf(':', idx);
          if (idx < 0) return fallback;
          return msg.substring(idx + 1).toFloat();
        };
        gains.rate_roll_p  = getF("\"rrp\"", gains.rate_roll_p);
        gains.rate_roll_i  = getF("\"rri\"", gains.rate_roll_i);
        gains.rate_roll_d  = getF("\"rrd\"", gains.rate_roll_d);
        gains.rate_pitch_p = getF("\"rpp\"", gains.rate_pitch_p);
        gains.rate_pitch_i = getF("\"rpi\"", gains.rate_pitch_i);
        gains.rate_pitch_d = getF("\"rpd\"", gains.rate_pitch_d);
        gains.rate_yaw_p   = getF("\"ryp\"", gains.rate_yaw_p);
        gains.rate_yaw_i   = getF("\"ryi\"", gains.rate_yaw_i);
        gains.rate_yaw_d   = getF("\"ryd\"", gains.rate_yaw_d);
        gains.angle_roll_p  = getF("\"arp\"", gains.angle_roll_p);
        gains.angle_roll_i  = getF("\"ari\"", gains.angle_roll_i);
        gains.angle_roll_d  = getF("\"ard\"", gains.angle_roll_d);
        gains.angle_pitch_p = getF("\"app\"", gains.angle_pitch_p);
        gains.angle_pitch_i = getF("\"api\"", gains.angle_pitch_i);
        gains.angle_pitch_d = getF("\"apd\"", gains.angle_pitch_d);
        gains.rate_max  = getF("\"rmax\"", gains.rate_max);
        gains.angle_max = getF("\"amax\"", gains.angle_max);
        pid_roll_rate.init(gains.rate_roll_p, gains.rate_roll_i, gains.rate_roll_d, 100, 150);
        pid_pitch_rate.init(gains.rate_pitch_p, gains.rate_pitch_i, gains.rate_pitch_d, 100, 150);
        pid_yaw_rate.init(gains.rate_yaw_p, gains.rate_yaw_i, gains.rate_yaw_d, 100, 100);
        pid_roll_angle.init(gains.angle_roll_p, gains.angle_roll_i, gains.angle_roll_d, gains.angle_max, gains.rate_max);
        pid_pitch_angle.init(gains.angle_pitch_p, gains.angle_pitch_i, gains.angle_pitch_d, gains.angle_max, gains.rate_max);
        Serial.println("[CMD] PID updated");
      }
      break;
    }
    default: break;
  }
}

// ================= Telemetry =================
void sendTelemetry() {
  if (ws.connectedClients() == 0) return;
  String json = "{\"t\":\"telem\","
    "\"r\":" + String(imu.att.roll, 1) + ","
    "\"p\":" + String(imu.att.pitch, 1) + ","
    "\"y\":" + String(imu.att.yaw_rate, 1) + ","
    "\"hz\":" + String(measuredHz) + ","
    "\"v\":" + String(vbat, 2) + ","
    "\"lowv\":" + String((BAT_WARN_V > 0.0f && vbat < BAT_WARN_V) ? 1 : 0) + ","
    "\"a\":" + String(ctrl.armed ? 1 : 0) + ","
    "\"m\":" + String((int)ctrl.mode) + "}";
  ws.broadcastTXT(json);
}

// ================= Flight Task =================
void flightTask(void *param) {
  Serial.println("[TASK] Flight task started on Core 1");

  // This is an intentional high-rate real-time loop. Remove it from the
  // Task Watchdog so a tight armed iteration can't trip TG0WDT and reset
  // the chip. (Harmless if it was never subscribed.)
  esp_task_wdt_delete(NULL);

  TickType_t lastWake = xTaskGetTickCount();
  uint32_t prev = micros();
  bool wasArmed = false;

  while (1) {
    float dt = (micros() - prev) * 1e-6f;
    prev = micros();
    if (dt <= 0 || dt > 0.05f) dt = 0.004f;

    IMUData d;
    static int imuFail = 0;

    if (!imu.read(d)) {
      imuFail++;
      if (imuFail > 50) {
        motors.stop();
        portENTER_CRITICAL(&mux);
        ctrl.armed = false;
        portEXIT_CRITICAL(&mux);
        Serial.println("[FAIL] IMU lost");
        imuFail = 0;
      }
      vTaskDelay(1);
      lastWake = xTaskGetTickCount();  // resync so recovery doesn't burst
      continue;
    }
    imuFail = 0;

    imu.updateAttitude(d, dt);

    CtrlState local;
    portENTER_CRITICAL(&mux);
    local = ctrl;
    portEXIT_CRITICAL(&mux);

    // Failsafe: if no control packet for FAILSAFE_TIMEOUT_MS while armed,
    // disarm. Guards against silent WiFi loss where the WS never closes.
    if (local.armed && (millis() - lastCtrlMs) > FAILSAFE_TIMEOUT_MS) {
      portENTER_CRITICAL(&mux);
      ctrl.armed = false;
      ctrl.throttle = 0;
      portEXIT_CRITICAL(&mux);
      local.armed = false;
      static uint32_t lastFsLog = 0;
      if (millis() - lastFsLog > 1000) {
        Serial.println("[FAIL] Control link lost - failsafe disarm");
        lastFsLog = millis();
      }
    }

    // Loop rate measurement
    loopCount++;
    if (millis() - lastHzCalc >= 1000) {
      measuredHz = loopCount;
      loopCount = 0;
      lastHzCalc = millis();
    }

    if (!local.armed) {
      motors.stop();
      // Clear integrators while disarmed so a stale I-term can't kick the
      // motors on the next arm.
      pid_roll_rate.reset();
      pid_pitch_rate.reset();
      pid_yaw_rate.reset();
      pid_roll_angle.reset();
      pid_pitch_angle.reset();
      wasArmed = false;
      vTaskDelayUntil(&lastWake, 4);
      continue;
    }

    // Just armed this iteration: resync the loop clock so vTaskDelayUntil
    // doesn't see a stale deadline and spin without yielding (which would
    // starve core 1 and trip the task watchdog -> reset).
    if (!wasArmed) {
      wasArmed = true;
      lastWake = xTaskGetTickCount();
    }

    // PID computation
    float roll_cmd, pitch_cmd, yaw_cmd;

    if (local.mode == MODE_STABILIZE) {
      float roll_rate_sp  = pid_roll_angle.update(local.roll * gains.angle_max, imu.att.roll, dt);
      float pitch_rate_sp = pid_pitch_angle.update(local.pitch * gains.angle_max, imu.att.pitch, dt);
      roll_cmd  = pid_roll_rate.update(roll_rate_sp, d.gx, dt);
      pitch_cmd = pid_pitch_rate.update(pitch_rate_sp, d.gy, dt);
    } else {
      roll_cmd  = pid_roll_rate.update(local.roll * gains.rate_max, d.gx, dt);
      pitch_cmd = pid_pitch_rate.update(local.pitch * gains.rate_max, d.gy, dt);
    }

    yaw_cmd = pid_yaw_rate.update(local.yaw * gains.rate_max, d.gz, dt);

    // Motor mixing — props-in: FL=CCW, FR=CW, RR=CCW, RL=CW
    uint8_t out[4];
    float thr = local.throttle * MOTOR_MAX;

    if (thr < MOTOR_IDLE) {
#if MOTOR_IDLE_SPIN
      // Armed but low/zero throttle: hold a small idle spin on all motors
      // so the craft keeps control authority and motors don't restart from
      // standstill mid-flight.
      uint8_t idle[4] = { MOTOR_IDLE, MOTOR_IDLE, MOTOR_IDLE, MOTOR_IDLE };
      motors.set(idle);
#else
      // Bench-safe: stop dead at zero throttle.
      motors.stop();
#endif
    } else {
      // Yaw signs follow prop directions: CCW props (FL, RR) get +yaw,
      // CW props (FR, RL) get -yaw, so reaction torque yaws the frame
      // the commanded way instead of fighting itself.
#if MOTOR_IDLE_SPIN
      // Floor flying outputs at idle so no individual motor stops in air.
      out[MOT_FL] = clampMotorIdle(thr - roll_cmd + pitch_cmd + yaw_cmd);
      out[MOT_FR] = clampMotorIdle(thr + roll_cmd + pitch_cmd - yaw_cmd);
      out[MOT_RR] = clampMotorIdle(thr + roll_cmd - pitch_cmd + yaw_cmd);
      out[MOT_RL] = clampMotorIdle(thr - roll_cmd - pitch_cmd - yaw_cmd);
#else
      out[MOT_FL] = clampMotor(thr - roll_cmd + pitch_cmd + yaw_cmd);
      out[MOT_FR] = clampMotor(thr + roll_cmd + pitch_cmd - yaw_cmd);
      out[MOT_RR] = clampMotor(thr + roll_cmd - pitch_cmd + yaw_cmd);
      out[MOT_RL] = clampMotor(thr - roll_cmd - pitch_cmd - yaw_cmd);
#endif
      motors.set(out);
    }

    // Always yield at least 1 tick so the core-1 idle task runs and the
    // watchdog stays fed. vTaskDelayUntil alone can stop yielding if a slow
    // iteration pushes the deadline into the past; this guarantees a yield.
    vTaskDelayUntil(&lastWake, 2);
    vTaskDelay(0);  // explicit reschedule point
  }
}

uint8_t clampMotor(float v) {
  if (v < MOTOR_MIN) return MOTOR_MIN;
  if (v > MOTOR_MAX) return MOTOR_MAX;
  return (uint8_t)v;
}

// Like clampMotor but floors at MOTOR_IDLE — used for flying outputs so a
// motor commanded low by the mixer keeps spinning instead of stopping.
uint8_t clampMotorIdle(float v) {
  if (v < MOTOR_IDLE) return MOTOR_IDLE;
  if (v > MOTOR_MAX) return MOTOR_MAX;
  return (uint8_t)v;
}

// ================= RGB LED (WS2812B) =================
// Uses the ESP32 core's built-in rgbLedWrite() — no extra library needed.
void rgbSet(uint8_t r, uint8_t g, uint8_t b) {
  rgbLedWrite(PIN_RGB, r, g, b);
}

// Blink one color for `duration_ms`, toggling every RGB_BLINK_MS.
// Keeps Serial responsive; used during the startup wait + IMU init.
void rgbBlinkFor(uint32_t duration_ms, uint8_t r, uint8_t g, uint8_t b) {
  uint32_t start = millis();
  bool on = false;
  uint32_t lastToggle = 0;
  while (millis() - start < duration_ms) {
    if (millis() - lastToggle >= RGB_BLINK_MS) {
      on = !on;
      if (on) rgbSet(r, g, b);
      else    rgbSet(0, 0, 0);
      lastToggle = millis();
    }
    delay(5);
  }
}

// ================= Setup =================
void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=============================");
  Serial.println("  QYVERRA FC v3");
  Serial.println("=============================");

  motors.begin();
  motors.stop();

  // RGB LED: start blinking blue immediately and hold off IMU init for
  // STARTUP_DELAY_MS so the board can settle / be set down level.
  Serial.printf("[0] Startup hold %lu ms (blink) — place level & still...\n",
                (unsigned long)STARTUP_DELAY_MS);
  rgbBlinkFor(STARTUP_DELAY_MS, 0, 0, 60);   // blue blink during wait

  // Battery ADC: 11 dB attenuation -> ~0..3.1V usable range on the pin.
  // With the /2 divider that covers VBAT up to ~6.2V (1S Li-ion is fine).
  // (ADC_11db is the widely-compatible name; newer cores alias it ADC_12db.)
  analogSetPinAttenuation(PIN_BAT_SENSE, ADC_11db);
  readBattery();  // prime the filter

  Serial.println("[1] IMU init");
  rgbSet(40, 20, 0);   // amber: init in progress
  if (!imu.begin()) {
    Serial.println("[FATAL] IMU failed");
    // Solid red forever on failure.
    while (1) { rgbSet(80, 0, 0); delay(1000); }
  }

  Serial.println("[2] Calibrating — KEEP STILL...");
  rgbSet(40, 20, 0);   // amber during calibration
  imu.calibrate(500);

  // IMU up: switch to solid green.
  rgbSet(0, 60, 0);
  Serial.println("[IMU] OK — LED green");

  Serial.println("[3] PID init");
  pid_roll_rate.init(gains.rate_roll_p, gains.rate_roll_i, gains.rate_roll_d, 100, 150);
  pid_pitch_rate.init(gains.rate_pitch_p, gains.rate_pitch_i, gains.rate_pitch_d, 100, 150);
  pid_yaw_rate.init(gains.rate_yaw_p, gains.rate_yaw_i, gains.rate_yaw_d, 100, 100);
  pid_roll_angle.init(gains.angle_roll_p, gains.angle_roll_i, gains.angle_roll_d, gains.angle_max, gains.rate_max);
  pid_pitch_angle.init(gains.angle_pitch_p, gains.angle_pitch_i, gains.angle_pitch_d, gains.angle_max, gains.rate_max);

  Serial.println("[4] Flight task -> Core 1");
  xTaskCreatePinnedToCore(flightTask, "flight", 16384, NULL, 5, NULL, 1);
  delay(500);

  Serial.println("[5] WiFi AP");
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);
  WiFi.setTxPower(WIFI_POWER_13dBm);
  Serial.printf("[WIFI] SSID: %s  IP: %s\n", ssid, WiFi.softAPIP().toString().c_str());

  server.on("/", []() { server.send(200, "text/html", html); });
  server.begin();

  ws.begin();
  ws.onEvent(wsEvent);

  Serial.println("[READY]");
  Serial.println("=============================\n");
}

// ================= Loop =================
uint32_t lastTelem = 0;

void loop() {
  server.handleClient();
  ws.loop();

  if (millis() - lastTelem >= 100) {
    lastTelem = millis();
    readBattery();
    sendTelemetry();
  }

#if DEBUG_LOG
  static uint32_t lastBeat = 0;
  if (millis() - lastBeat >= 1000) {
    lastBeat = millis();
    portENTER_CRITICAL(&mux);
    bool a = ctrl.armed; float t = ctrl.throttle; FlightMode m = ctrl.mode;
    portEXIT_CRITICAL(&mux);
    DLOG("[STAT] armed=%d thr=%.2f mode=%s vbat=%.2f clients=%u loopHz=%u rxAge=%lums\n",
         a, t, (m == MODE_STABILIZE ? "STAB" : "RATE"), vbat,
         ws.connectedClients(), measuredHz,
         (unsigned long)(millis() - lastCtrlMs));
  }
#endif
}