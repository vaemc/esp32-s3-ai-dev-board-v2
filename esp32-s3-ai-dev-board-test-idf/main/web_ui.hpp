#pragma once

// SoftAP offline UI — no external CDN
static const char kWebUiHtml[] = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0a0f14">
<title>ESP32-S3 AI Board</title>
<style>
:root{
  --bg:#0a0f14;
  --panel:#111820;
  --panel2:#172029;
  --line:rgba(180,210,230,.10);
  --line2:rgba(180,210,230,.18);
  --text:#e8eef4;
  --muted:rgba(232,238,244,.52);
  --accent:#3ecfbf;
  --accent2:#5eead4;
  --accent-dim:rgba(62,207,191,.14);
  --fwd:#3ecf8e;
  --rev:#ff7a59;
  --stop:#7a8794;
  --warn:#f0c14a;
  --radius:16px;
  --font:"Avenir Next","Segoe UI","PingFang SC","Hiragino Sans GB","Microsoft YaHei",sans-serif;
}
*{box-sizing:border-box;margin:0;padding:0}
html,body{min-height:100%}
body{
  font-family:var(--font);
  color:var(--text);
  background:
    radial-gradient(900px 480px at 8% -8%, rgba(62,207,191,.16), transparent 55%),
    radial-gradient(700px 420px at 100% 0%, rgba(56,120,180,.14), transparent 50%),
    linear-gradient(180deg,#0c131a 0%, var(--bg) 40%);
  -webkit-font-smoothing:antialiased;
  padding:max(18px,env(safe-area-inset-top)) 16px max(24px,env(safe-area-inset-bottom));
}
button,input{font:inherit;color:inherit}
button{border:0;cursor:pointer;background:none}
.wrap{max-width:920px;margin:0 auto;display:grid;gap:18px}
.hero{
  display:flex;align-items:flex-end;justify-content:space-between;gap:12px;flex-wrap:wrap;
}
.brand{display:grid;gap:4px}
.brand em{
  font-style:normal;font-size:.72rem;letter-spacing:.22em;text-transform:uppercase;color:var(--muted);
}
.brand h1{
  font-size:clamp(1.35rem,3.6vw,1.85rem);font-weight:700;letter-spacing:-.02em;line-height:1.15;
}
.brand p{color:var(--muted);font-size:.9rem;margin-top:2px}
.badge{
  display:inline-flex;align-items:center;gap:8px;
  padding:8px 12px;border-radius:999px;border:1px solid var(--line);
  background:rgba(17,24,32,.75);backdrop-filter:blur(8px);font-size:.78rem;color:var(--muted);
}
.dot{width:8px;height:8px;border-radius:50%;background:var(--warn);box-shadow:0 0 0 3px rgba(240,193,74,.18)}
.dot.on{background:var(--accent);box-shadow:0 0 0 3px rgba(62,207,191,.2)}
.tabs{
  display:grid;grid-template-columns:repeat(3,1fr);gap:8px;
  padding:6px;border-radius:14px;background:rgba(17,24,32,.8);border:1px solid var(--line);
}
.tab{
  padding:12px 10px;border-radius:10px;color:var(--muted);font-weight:600;letter-spacing:.02em;
  transition:background .2s,color .2s,transform .15s;
}
.tab:hover{color:var(--text)}
.tab.active{
  background:linear-gradient(180deg,rgba(62,207,191,.18),rgba(62,207,191,.08));
  color:var(--accent2);border:1px solid rgba(62,207,191,.28);
}
.panel{
  display:none;animation:in .28s ease;
  background:linear-gradient(180deg,rgba(23,32,41,.92),rgba(17,24,32,.92));
  border:1px solid var(--line);border-radius:var(--radius);padding:18px;box-shadow:0 18px 50px rgba(0,0,0,.28);
}
.panel.active{display:block}
@keyframes in{from{opacity:0;transform:translateY(6px)}to{opacity:1;transform:none}}
.panel-head{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:16px;flex-wrap:wrap}
.panel-head h2{font-size:1.05rem;font-weight:650}
.panel-head span{color:var(--muted);font-size:.82rem}
.grid{display:grid;gap:12px}
.motor-grid{grid-template-columns:repeat(auto-fit,minmax(240px,1fr))}
.servo-grid{grid-template-columns:1fr}
.card{
  background:var(--panel2);border:1px solid var(--line);border-radius:14px;padding:14px 14px 12px;
}
.card-top{display:flex;align-items:center;justify-content:space-between;margin-bottom:12px}
.card-top strong{font-size:.95rem}
.card-top small{color:var(--muted);font-size:.75rem}
.dirs{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px;margin-bottom:12px}
.btn{
  padding:11px 10px;border-radius:11px;font-weight:650;letter-spacing:.02em;
  border:1px solid transparent;transition:transform .12s,background .15s,border-color .15s,opacity .15s;
}
.btn:active{transform:scale(.97)}
.btn.fwd{background:rgba(62,207,142,.14);color:var(--fwd);border-color:rgba(62,207,142,.28)}
.btn.rev{background:rgba(255,122,89,.14);color:var(--rev);border-color:rgba(255,122,89,.28)}
.btn.stop{background:rgba(122,135,148,.14);color:#c5ced6;border-color:rgba(122,135,148,.28)}
.btn.ghost{background:rgba(255,255,255,.04);border-color:var(--line);color:var(--text)}
.btn.active-fwd{background:rgba(62,207,142,.28);box-shadow:inset 0 0 0 1px rgba(62,207,142,.35)}
.btn.active-rev{background:rgba(255,122,89,.28);box-shadow:inset 0 0 0 1px rgba(255,122,89,.35)}
.btn.active-stop{background:rgba(122,135,148,.28)}
.row{display:flex;align-items:center;gap:10px}
.row label{min-width:42px;color:var(--muted);font-size:.8rem}
.row output{min-width:42px;text-align:right;font-variant-numeric:tabular-nums;color:var(--accent2);font-weight:650}
input[type=range]{
  -webkit-appearance:none;appearance:none;width:100%;height:6px;border-radius:999px;
  background:linear-gradient(90deg,var(--accent-dim),rgba(255,255,255,.08));outline:none;
}
input[type=range]::-webkit-slider-thumb{
  -webkit-appearance:none;width:18px;height:18px;border-radius:50%;
  background:var(--accent2);border:2px solid #0a0f14;box-shadow:0 0 0 4px rgba(62,207,191,.18);
}
.servo-item{display:grid;gap:8px;padding:12px 0;border-bottom:1px solid var(--line)}
.servo-item:last-child{border-bottom:0;padding-bottom:0}
.servo-item:first-child{padding-top:0}
.servo-meta{display:flex;justify-content:space-between;align-items:center}
.actions{display:flex;gap:8px;flex-wrap:wrap}
.mode-label{
  margin:12px 0 8px;font-size:.72rem;letter-spacing:.14em;text-transform:uppercase;color:var(--muted);
}
.mode-label:first-of-type{margin-top:0}
.hint{color:var(--muted);font-size:.75rem;margin-top:8px;line-height:1.4}
.cam-stage{
  position:relative;border-radius:14px;overflow:hidden;background:#05080c;
  border:1px solid var(--line);aspect-ratio:16/10;display:grid;place-items:center;
}
.cam-stage img{width:100%;height:100%;object-fit:contain;display:block;background:#05080c}
.cam-empty{position:absolute;inset:0;display:grid;place-items:center;gap:8px;color:var(--muted);text-align:center;padding:20px}
.cam-empty strong{color:var(--text);font-size:1rem}
.toast{
  position:fixed;left:50%;bottom:24px;transform:translateX(-50%) translateY(20px);
  background:rgba(17,24,32,.92);border:1px solid var(--line2);color:var(--text);
  padding:10px 14px;border-radius:12px;font-size:.85rem;opacity:0;pointer-events:none;
  transition:opacity .2s,transform .2s;z-index:20;backdrop-filter:blur(10px);
}
.toast.show{opacity:1;transform:translateX(-50%) translateY(0)}
@media (max-width:560px){
  .tabs{gap:4px}.tab{padding:11px 6px;font-size:.86rem}
}
</style>
</head>
<body>
<div class="wrap">
  <header class="hero">
    <div class="brand">
      <em>ESP32-S3 AI Dev Board</em>
      <h1>综合测试台</h1>
      <p>电机 · 舵机 · USB 摄像头</p>
    </div>
    <div class="badge"><span class="dot" id="aliveDot"></span><span id="aliveText">连接中…</span></div>
  </header>

  <nav class="tabs" role="tablist">
    <button class="tab active" data-tab="motors" role="tab">电机</button>
    <button class="tab" data-tab="servos" role="tab">舵机</button>
    <button class="tab" data-tab="camera" role="tab">摄像头</button>
  </nav>

  <section class="panel active" id="panel-motors">
    <div class="panel-head">
      <h2>四路电机</h2>
      <span>数字高低电平 / PWM 调速 分开控制</span>
    </div>
    <div class="actions" style="margin-bottom:14px">
      <button class="btn fwd" id="runAllMotors">全部转动</button>
      <button class="btn ghost" id="stopAllMotors">全部停止</button>
    </div>
    <div class="grid motor-grid" id="motorGrid"></div>
  </section>

  <section class="panel" id="panel-servos">
    <div class="panel-head">
      <h2>七路舵机</h2>
      <span>独立角度 0°–180°</span>
    </div>
    <div class="actions" style="margin-bottom:8px">
      <button class="btn ghost" id="centerServos">全部回中 90°</button>
    </div>
    <div class="grid servo-grid" id="servoGrid"></div>
  </section>

  <section class="panel" id="panel-camera">
    <div class="panel-head">
      <h2>USB 摄像头</h2>
      <span id="camStatus">检测中…</span>
    </div>
    <div class="cam-stage">
      <img id="camImg" alt="camera stream" style="display:none">
      <div class="cam-empty" id="camEmpty">
        <strong>等待画面</strong>
        <div>插入 UVC 摄像头后自动拉流<br>DM→GPIO19 · DP→GPIO20</div>
      </div>
    </div>
  </section>
</div>
<div class="toast" id="toast"></div>
<script>
const motors=['A','B','C','D'];
const servoPins=[4,5,6,7,15,16,38];
const state={motors:motors.map(()=>({mode:'digital',dir:'stop',speed:60})),servos:servoPins.map(()=>90)};

const $=(s,el=document)=>el.querySelector(s);
const $$=(s,el=document)=>[...el.querySelectorAll(s)];
const toast=(m)=>{const t=$('#toast');t.textContent=m;t.classList.add('show');clearTimeout(toast._t);toast._t=setTimeout(()=>t.classList.remove('show'),1600)};

async function api(path,body){
  const opt=body?{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)}:{};
  const r=await fetch(path,opt);
  if(!r.ok) throw new Error(await r.text());
  const ct=r.headers.get('content-type')||'';
  return ct.includes('json')?r.json():r.text();
}

function renderMotors(){
  const root=$('#motorGrid');
  root.innerHTML=motors.map((name,i)=>{
    const m=state.motors[i];
    const dig=m.mode==='digital';
    const pwm=m.mode==='pwm';
    return `<div class="card" data-motor="${i}">
      <div class="card-top"><strong>电机 ${name}</strong><small>${dig?'数字模式':pwm?'PWM 模式':'停止'}</small></div>
      <div class="mode-label">高低电平</div>
      <div class="dirs">
        <button class="btn fwd ${dig&&m.dir==='fwd'?'active-fwd':''}" data-mode="digital" data-dir="fwd">正转</button>
        <button class="btn stop ${m.dir==='stop'?'active-stop':''}" data-mode="digital" data-dir="stop">停止</button>
        <button class="btn rev ${dig&&m.dir==='rev'?'active-rev':''}" data-mode="digital" data-dir="rev">反转</button>
      </div>
      <div class="hint">IN1/IN2：1/0 正转 · 0/1 反转 · 0/0 停止（满占空）</div>
      <div class="mode-label">PWM 调速</div>
      <div class="dirs">
        <button class="btn fwd ${pwm&&m.dir==='fwd'?'active-fwd':''}" data-mode="pwm" data-dir="fwd">正转</button>
        <button class="btn stop ${m.dir==='stop'?'active-stop':''}" data-mode="pwm" data-dir="stop">停止</button>
        <button class="btn rev ${pwm&&m.dir==='rev'?'active-rev':''}" data-mode="pwm" data-dir="rev">反转</button>
      </div>
      <div class="row" style="margin-top:10px">
        <label>速度</label>
        <input type="range" min="0" max="100" value="${m.speed}" data-speed>
        <output>${m.speed}%</output>
      </div>
      <div class="hint">一脚低电平，另一脚 PWM · 拖动滑条立即按当前方向调速</div>
    </div>`;
  }).join('');
  root.querySelectorAll('.card').forEach(card=>{
    const i=+card.dataset.motor;
    card.querySelectorAll('[data-dir]').forEach(btn=>{
      btn.onclick=async()=>{
        const dir=btn.dataset.dir;
        const mode=btn.dataset.mode;
        state.motors[i].mode=mode;
        state.motors[i].dir=dir;
        try{
          if(mode==='pwm'){
            const speed=dir==='stop'?0:(state.motors[i].speed||60);
            if(dir!=='stop') state.motors[i].speed=speed;
            await api('/api/motor',{id:i,mode:'pwm',dir,speed});
          }else{
            state.motors[i].speed=0;
            await api('/api/motor',{id:i,mode:'digital',dir});
          }
          renderMotors();
        }catch(e){toast('电机指令失败')}
      };
    });
    const range=card.querySelector('[data-speed]');
    const out=card.querySelector('output');
    range.oninput=()=>{out.textContent=range.value+'%';state.motors[i].speed=+range.value};
    range.onchange=async()=>{
      state.motors[i].speed=+range.value;
      const dir=state.motors[i].dir==='stop'?'fwd':state.motors[i].dir;
      state.motors[i].mode='pwm';
      state.motors[i].dir=dir;
      try{await api('/api/motor',{id:i,mode:'pwm',dir,speed:state.motors[i].speed});renderMotors()}
      catch(e){toast('调速失败')}
    };
  });
}

function renderServos(){
  const root=$('#servoGrid');
  root.innerHTML=`<div class="card">${servoPins.map((pin,i)=>`
    <div class="servo-item" data-servo="${i}">
      <div class="servo-meta"><strong>舵机 ${i+1}</strong><small>GPIO ${pin} · <span class="ang">${state.servos[i]}°</span></small></div>
      <div class="row">
        <label>角度</label>
        <input type="range" min="0" max="180" value="${state.servos[i]}" data-angle>
        <output>${state.servos[i]}°</output>
      </div>
    </div>`).join('')}</div>`;
  root.querySelectorAll('[data-servo]').forEach(row=>{
    const i=+row.dataset.servo;
    const range=row.querySelector('[data-angle]');
    const out=row.querySelector('output');
    const ang=row.querySelector('.ang');
    const push=async()=>{
      state.servos[i]=+range.value;
      out.textContent=range.value+'°';
      ang.textContent=range.value+'°';
      try{await api('/api/servo',{id:i,angle:state.servos[i]})}catch(e){toast('舵机指令失败')}
    };
    range.oninput=()=>{out.textContent=range.value+'°';ang.textContent=range.value+'°'};
    range.onchange=push;
  });
}

let activeTab='motors';
let camStarted=false;

function stopCam(){
  const img=$('#camImg'), empty=$('#camEmpty');
  img.onload=null;
  img.onerror=null;
  img.removeAttribute('src');
  img.style.display='none';
  empty.style.display='grid';
  camStarted=false;
}

function startCam(){
  if(camStarted) return;
  camStarted=true;
  const img=$('#camImg'), empty=$('#camEmpty');
  empty.style.display='grid';
  img.style.display='none';
  img.onload=()=>{img.style.display='block';empty.style.display='none'};
  img.onerror=()=>{img.style.display='none';empty.style.display='grid'};
  img.src='/stream?ts='+Date.now();
}

async function leaveTab(tab){
  if(tab==='motors'){
    try{
      await api('/api/motor/stop_all',{});
      state.motors.forEach(m=>{m.mode='digital';m.dir='stop';m.speed=0});
    }catch(e){}
  }else if(tab==='camera'){
    stopCam();
  }
}

async function enterTab(tab){
  $$('.tab').forEach(t=>t.classList.toggle('active', t.dataset.tab===tab));
  $$('.panel').forEach(p=>p.classList.toggle('active', p.id==='panel-'+tab));
  activeTab=tab;
  if(tab==='motors') renderMotors();
  if(tab==='servos') renderServos();
  if(tab==='camera') startCam();
}

$$('.tab').forEach(tab=>{
  tab.onclick=async()=>{
    const next=tab.dataset.tab;
    if(next===activeTab) return;
    await leaveTab(activeTab);
    await enterTab(next);
  };
});

$('#runAllMotors').onclick=async()=>{
  try{
    await Promise.all(motors.map((_,i)=>api('/api/motor',{id:i,mode:'digital',dir:'fwd'})));
    state.motors.forEach(m=>{m.mode='digital';m.dir='fwd';m.speed=0});
    renderMotors();
    toast('四路电机高低电平正转');
  }catch(e){toast('全部转动失败')}
};
$('#stopAllMotors').onclick=async()=>{
  try{await api('/api/motor/stop_all',{});state.motors.forEach(m=>{m.mode='digital';m.dir='stop';m.speed=0});renderMotors();toast('电机已全部停止')}
  catch(e){toast('停止失败')}
};
$('#centerServos').onclick=async()=>{
  try{await api('/api/servo/center',{});state.servos=state.servos.map(()=>90);renderServos();toast('舵机已回中')}
  catch(e){toast('回中失败')}
};

async function poll(){
  try{
    const s=await api('/api/status');
    $('#aliveDot').classList.add('on');
    $('#aliveText').textContent=(s.ssid?s.ssid+' · ':'')+'192.168.4.1';
    if(activeTab==='camera'){
      $('#camStatus').textContent=s.camera_connected?'UVC 已连接 · MJPEG':'等待 UVC 设备…';
    }
    if(activeTab==='motors' && Array.isArray(s.motors)){
      s.motors.forEach((m,i)=>{if(state.motors[i]){state.motors[i].mode=m.mode||'digital';state.motors[i].dir=m.dir;state.motors[i].speed=m.speed}});
    }
    if(activeTab==='servos' && Array.isArray(s.servos)){
      s.servos.forEach((a,i)=>{if(i<state.servos.length) state.servos[i]=a});
    }
  }catch(e){
    $('#aliveDot').classList.remove('on');
    $('#aliveText').textContent='连接断开';
  }
}

enterTab('motors');
poll();
setInterval(poll,2500);
</script>
</body>
</html>
)HTML";
