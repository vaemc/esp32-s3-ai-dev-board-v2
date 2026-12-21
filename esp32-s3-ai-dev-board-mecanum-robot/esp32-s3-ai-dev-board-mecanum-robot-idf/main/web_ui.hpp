/**
 * @file web_ui.hpp
 * @brief 麦克纳姆轮遥控网页（UI 参考 esp32-motor-drive-board-robot-arduino）
 *
 * 协议：
 *   {"dp":"direction","value":"forward|...|stop"}
 *   {"dp":"servo","value":0-180}   // 摄像头云台
 * 控制优先 HTTP POST /api/command（可靠）；WebSocket 为辅。
 * 摄像头：GET /stream MJPEG（服务端异步推流，不阻塞控制）。
 */
#pragma once

inline constexpr const char kWebUiHtml[] = R"HTML(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8"/>
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover"/>
<meta name="apple-mobile-web-app-capable" content="yes"/>
<meta name="theme-color" content="#0c1218"/>
<title>Mecanum Robot</title>
<style>
:root{
  --bg0:#0c1218;--bg1:#121b24;--panel:rgba(22,32,43,.78);--stroke:rgba(148,178,198,.16);
  --text:#e8eef4;--muted:#8fa3b5;--accent:#3ecfb2;--accent-2:#f0b35a;--danger:#ff6b7a;
  --shadow:0 18px 50px rgba(0,0,0,.42);--radius:22px;--pad:clamp(14px,3vw,22px);--btn:76px;
  font-family:"Segoe UI",ui-sans-serif,system-ui,-apple-system,sans-serif;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;min-height:100%;background:var(--bg0);color:var(--text)}
body{
  background:
    radial-gradient(1200px 700px at 12% -10%,rgba(62,207,178,.18),transparent 55%),
    radial-gradient(900px 600px at 100% 0%,rgba(240,179,90,.12),transparent 45%),
    linear-gradient(165deg,var(--bg0),var(--bg1) 55%,#0a1016);
  min-height:100dvh;-webkit-touch-callout:none;-webkit-user-select:none;user-select:none;overscroll-behavior:none
}
input,.footer code{-webkit-user-select:text;user-select:text;-webkit-touch-callout:default}
.app{max-width:560px;margin:0 auto;padding:calc(16px + env(safe-area-inset-top)) var(--pad) calc(24px + env(safe-area-inset-bottom))}
.hero{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:18px}
.brand{display:flex;align-items:center;gap:12px}
.logo{
  width:44px;height:44px;border-radius:14px;display:grid;place-items:center;
  background:linear-gradient(145deg,rgba(62,207,178,.28),rgba(62,207,178,.05));
  border:1px solid rgba(62,207,178,.35);color:var(--accent);box-shadow:var(--shadow)
}
.brand h1{margin:0;font-size:1.15rem;letter-spacing:.02em;font-weight:700}
.brand p{margin:2px 0 0;color:var(--muted);font-size:.78rem}
.pill{
  display:inline-flex;align-items:center;gap:8px;padding:8px 12px;border-radius:999px;
  background:rgba(255,255,255,.04);border:1px solid var(--stroke);font-size:.75rem;color:var(--muted)
}
.pill .dot{width:8px;height:8px;border-radius:50%;background:var(--danger);box-shadow:0 0 0 4px rgba(255,107,122,.12)}
.pill.ok .dot{background:var(--accent);box-shadow:0 0 0 4px rgba(62,207,178,.14)}
.pill.ok{color:#b7f3e5}
.panel{
  background:var(--panel);backdrop-filter:blur(16px);-webkit-backdrop-filter:blur(16px);
  border:1px solid var(--stroke);border-radius:var(--radius);box-shadow:var(--shadow);padding:16px
}
.panel + .panel{margin-top:14px}
.section-title{display:flex;align-items:center;justify-content:space-between;margin-bottom:12px}
.section-title h2{margin:0;font-size:.92rem;font-weight:650;letter-spacing:.04em;text-transform:uppercase;color:#c5d4e0}
.section-title span{font-size:.78rem;color:var(--muted)}
.cam-wrap{
  position:relative;width:100%;aspect-ratio:4/3;border-radius:16px;overflow:hidden;
  background:#070b10;border:1px solid rgba(255,255,255,.06)
}
.cam-wrap img{width:100%;height:100%;object-fit:contain;display:block;background:#000}
.cam-badge{
  position:absolute;left:10px;top:10px;padding:6px 10px;border-radius:999px;font-size:.72rem;
  background:rgba(0,0,0,.55);border:1px solid rgba(255,255,255,.12);color:#d7e6f2
}
.gimbal{display:flex;flex-direction:column;gap:14px}
.gimbal-head{display:flex;flex-direction:column;gap:10px}
.gimbal-head .meta{font-size:.75rem;color:var(--muted)}
.gimbal-btns{display:flex;gap:8px;flex-wrap:wrap}
.chip{
  border:1px solid rgba(255,255,255,.10);background:rgba(255,255,255,.04);color:var(--text);
  border-radius:999px;padding:8px 12px;font-size:.78rem;cursor:pointer
}
.chip:active{background:rgba(62,207,178,.22);border-color:rgba(62,207,178,.45)}
.cam-actions{display:flex;gap:8px;flex-wrap:wrap;margin-bottom:10px}
.chip.cam-on{
  background:rgba(62,207,178,.18);border-color:rgba(62,207,178,.42);color:#b7f3e5;font-weight:650
}
.chip.cam-on:active{background:rgba(62,207,178,.32)}
.row{display:flex;align-items:center;gap:12px}
.row label{min-width:64px;font-size:.82rem;color:var(--muted);display:flex;align-items:center;gap:6px}
.row label svg{width:16px;height:16px;color:var(--accent)}
.row .val{min-width:42px;text-align:right;font-variant-numeric:tabular-nums;font-weight:650}
input[type=range]{
  -webkit-appearance:none;appearance:none;width:100%;height:6px;border-radius:999px;
  background:linear-gradient(90deg,rgba(62,207,178,.55),rgba(240,179,90,.45));outline:none
}
input[type=range]::-webkit-slider-thumb{
  -webkit-appearance:none;width:22px;height:22px;border-radius:50%;
  background:#0f1720;border:2px solid var(--accent);box-shadow:0 4px 12px rgba(0,0,0,.35);cursor:pointer
}
.pad{display:flex;flex-direction:column;align-items:center;gap:12px;padding:8px 0 4px;touch-action:none}
.pad-row{display:flex;justify-content:center;gap:12px}
@media (max-width:420px){:root{--btn:68px}.pad,.pad-row{gap:10px}}
.dir{
  width:var(--btn);height:var(--btn);border:0;border-radius:22px;cursor:pointer;color:var(--text);
  background:linear-gradient(160deg,rgba(255,255,255,.08),rgba(255,255,255,.02));
  border:1px solid rgba(255,255,255,.08);
  display:grid;place-items:center;transition:transform .12s ease,background .12s ease,border-color .12s ease,box-shadow .12s ease;
  touch-action:none
}
.dir,.dir *{-webkit-user-select:none;user-select:none;pointer-events:none}
.dir{pointer-events:auto}
.dir svg{width:28px;height:28px}
.dir:active,.dir.pressed{
  transform:scale(.96);
  background:linear-gradient(160deg,rgba(62,207,178,.35),rgba(62,207,178,.12));
  border-color:rgba(62,207,178,.55);
  box-shadow:0 0 0 4px rgba(62,207,178,.12),0 10px 24px rgba(62,207,178,.18);color:#d9fff6
}
.dir.rotate:active,.dir.rotate.pressed{
  background:linear-gradient(160deg,rgba(240,179,90,.35),rgba(240,179,90,.12));
  border-color:rgba(240,179,90,.55);
  box-shadow:0 0 0 4px rgba(240,179,90,.12),0 10px 24px rgba(240,179,90,.16);color:#ffe8c2
}
.hint{margin:10px 2px 0;color:var(--muted);font-size:.75rem;text-align:center}
.footer{margin-top:16px;text-align:center;color:rgba(143,163,181,.75);font-size:.72rem}
.footer code{color:#b7c7d6}
</style>
</head>
<body>
<div class="app">
  <header class="hero">
    <div class="brand">
      <div class="logo" aria-hidden="true">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M19 17h2c.6 0 1-.4 1-1v-3c0-.9-.7-1.7-1.5-1.9C18.7 10.6 16 10 16 10s-1.3-1.4-2.2-2.3c-.5-.4-1.1-.7-1.8-.7H5c-.6 0-1.1.4-1.4.9l-1.4 2.9A3.7 3.7 0 0 0 2 12v4c0 .6.4 1 1 1h2"/><circle cx="7" cy="17" r="2"/><path d="M9 17h6"/><circle cx="17" cy="17" r="2"/></svg>
      </div>
      <div>
        <h1>Mecanum Robot</h1>
        <p>麦克纳姆轮 · 云台 · 摄像头</p>
      </div>
    </div>
    <div id="status" class="pill"><span class="dot"></span><span id="statusText">连接中</span></div>
  </header>

  <section class="panel">
    <div class="section-title">
      <h2>摄像头</h2>
      <span>USB UVC · MJPEG</span>
    </div>
    <div class="cam-actions">
      <button class="chip cam-on" id="camOpen" type="button">打开摄像头</button>
      <button class="chip" id="camClose" type="button">关闭摄像头</button>
    </div>
    <p class="hint" style="text-align:left;margin:0 0 10px">上电已拉高 <b>GPIO40</b> 给摄像头供电，页面会自动预览。<b>不用时请点「关闭摄像头」</b>，拉低 GPIO40 断电，避免发烫。</p>
    <div class="cam-wrap">
      <img id="cam" alt="camera" style="display:none"/>
      <div class="cam-badge" id="camBadge">未打开</div>
    </div>
  </section>

  <section class="panel">
    <div class="section-title">
      <h2>摄像头云台</h2>
      <span>GPIO38 · 水平 0–180°</span>
    </div>
    <div class="gimbal">
      <div class="gimbal-head">
        <div class="meta">拖动滑块转动云台 · 也可点快捷角</div>
        <div class="gimbal-btns">
          <button class="chip" type="button" data-angle="0">左 0°</button>
          <button class="chip" type="button" data-angle="90">中 90°</button>
          <button class="chip" type="button" data-angle="180">右 180°</button>
        </div>
      </div>
      <div class="row">
        <label>
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M14.5 4h-5L7 7H4a2 2 0 0 0-2 2v9a2 2 0 0 0 2 2h16a2 2 0 0 0 2-2V9a2 2 0 0 0-2-2h-3l-2.5-3z"/><circle cx="12" cy="13" r="3"/></svg>
          云台
        </label>
        <input id="servo" type="range" min="0" max="180" value="90"/>
        <div class="val" id="servoVal">90°</div>
      </div>
    </div>
  </section>

  <section class="panel">
    <div class="section-title">
      <h2>运动控制</h2>
      <span>十方向 · 松手即停</span>
    </div>
    <div class="pad" id="pad">
      <div class="pad-row">
        <button class="dir" data-dir="forwardLeft" aria-label="左前"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M7 17V7h10"/><path d="M17 17 7 7"/></svg></button>
        <button class="dir" data-dir="forward" aria-label="前进"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="m5 12 7-7 7 7"/><path d="M12 19V5"/></svg></button>
        <button class="dir" data-dir="forwardRight" aria-label="右前"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M17 17V7H7"/><path d="m7 17 10-10"/></svg></button>
      </div>
      <div class="pad-row">
        <button class="dir" data-dir="left" aria-label="左移"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="m12 19-7-7 7-7"/><path d="M19 12H5"/></svg></button>
        <button class="dir rotate" data-dir="counterclockwise" aria-label="逆时针"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M3 12a9 9 0 1 0 9-9 9.75 9.75 0 0 0-6.74 2.74L3 8"/><path d="M3 3v5h5"/></svg></button>
        <button class="dir rotate" data-dir="clockwise" aria-label="顺时针"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M21 12a9 9 0 1 1-9-9c2.52 0 4.93 1 6.74 2.74L21 8"/><path d="M21 3v5h-5"/></svg></button>
        <button class="dir" data-dir="right" aria-label="右移"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M5 12h14"/><path d="m12 5 7 7-7 7"/></svg></button>
      </div>
      <div class="pad-row">
        <button class="dir" data-dir="backwardLeft" aria-label="左后"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M7 7v10h10"/><path d="M17 7 7 17"/></svg></button>
        <button class="dir" data-dir="backward" aria-label="后退"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M12 5v14"/><path d="m19 12-7 7-7-7"/></svg></button>
        <button class="dir" data-dir="backwardRight" aria-label="右后"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M17 7v10H7"/><path d="m7 7 10 10"/></svg></button>
      </div>
    </div>
    <p class="hint">按住方向键移动，松开自动停车 · 支持平移 / 斜移 / 原地旋转</p>
  </section>

  <footer class="footer">
    SoftAP <code id="ssidHint">Mecanum-Robot-XXXXXX</code> · <code>http://192.168.4.1</code>
  </footer>
</div>
<script>
(function(){
  const statusEl = document.getElementById('status');
  const statusText = document.getElementById('statusText');
  const servoEl = document.getElementById('servo');
  const servoVal = document.getElementById('servoVal');
  const cam = document.getElementById('cam');
  const camBadge = document.getElementById('camBadge');
  const camOpen = document.getElementById('camOpen');
  const camClose = document.getElementById('camClose');

  let ws = null, wsReady = false, activeDir = null, servoTimer = null, holdTimer = null;
  let camStarted = false, camPowered = false, camBusy = false;

  function setStatus(ok, text){
    statusEl.classList.toggle('ok', !!ok);
    statusText.textContent = text;
  }

  function setGimbalUi(angle){
    servoEl.value = angle;
    servoVal.textContent = angle + '°';
  }

  // HTTP 为主（MJPEG 异步后也可随时 POST）；WS 有则并行加速
  function send(dp, value){
    const payload = JSON.stringify({dp, value});
    if(wsReady && ws && ws.readyState === 1){
      try{ ws.send(payload); }catch(_){}
    }
    fetch('/api/command', {
      method:'POST',
      headers:{'Content-Type':'application/json'},
      body:payload,
      keepalive:true
    }).then(function(r){
      if(r.ok) setStatus(true, '已连接');
      else setStatus(false, '指令失败');
    }).catch(function(){
      setStatus(false, '网络异常');
    });
  }

  function connectWs(){
    const proto = location.protocol === 'https:' ? 'wss://' : 'ws://';
    const url = proto + location.host + '/ws';
    try{ ws = new WebSocket(url); }catch(e){ return; }
    ws.onopen = function(){ wsReady = true; setStatus(true, '已连接'); };
    ws.onclose = function(){
      wsReady = false;
      setTimeout(connectWs, 1500);
    };
    ws.onerror = function(){ wsReady = false; };
  }

  function press(btn, dir){
    if(activeDir === dir) return;
    activeDir = dir;
    btn.classList.add('pressed');
    send('direction', dir);
    clearInterval(holdTimer);
    holdTimer = setInterval(function(){
      if(activeDir) send('direction', activeDir);
    }, 200);
  }
  function release(btn){
    btn.classList.remove('pressed');
    clearInterval(holdTimer);
    holdTimer = null;
    if(activeDir !== null){
      activeDir = null;
      send('direction', 'stop');
    }
  }

  const pad = document.getElementById('pad');
  function blockBrowserChrome(e){ e.preventDefault(); }
  ['contextmenu','selectstart','dragstart'].forEach(function(ev){
    pad.addEventListener(ev, blockBrowserChrome, {passive:false});
  });

  document.querySelectorAll('.dir').forEach(function(btn){
    const dir = btn.getAttribute('data-dir');
    btn.addEventListener('pointerdown', function(e){
      e.preventDefault();
      try{ btn.setPointerCapture(e.pointerId); }catch(_){}
      press(btn, dir);
    }, {passive:false});
    ['pointerup','pointercancel','lostpointercapture'].forEach(function(ev){
      btn.addEventListener(ev, function(){ release(btn); });
    });
  });

  window.addEventListener('blur', function(){
    if(activeDir !== null){
      activeDir = null;
      clearInterval(holdTimer);
      send('direction', 'stop');
      document.querySelectorAll('.dir.pressed').forEach(function(b){ b.classList.remove('pressed'); });
    }
  });

  function sendGimbal(angle){
    angle = Math.max(0, Math.min(180, Number(angle) || 0));
    setGimbalUi(angle);
    send('servo', angle);
  }

  servoEl.addEventListener('input', function(){
    servoVal.textContent = servoEl.value + '°';
    clearTimeout(servoTimer);
    servoTimer = setTimeout(function(){ send('servo', Number(servoEl.value)); }, 30);
  });
  document.querySelectorAll('.chip[data-angle]').forEach(function(btn){
    btn.addEventListener('click', function(){ sendGimbal(btn.getAttribute('data-angle')); });
  });

  function stopCam(){
    cam.removeAttribute('src');
    cam.style.display = 'none';
    camStarted = false;
    camBadge.textContent = '未打开';
  }
  function startCam(){
    if(camStarted) return;
    camStarted = true;
    camBadge.textContent = '等待画面';
    cam.src = '/stream?' + Date.now();
  }
  function setCamPower(on){
    return fetch('/api/camera', {
      method:'POST',
      headers:{'Content-Type':'application/json'},
      body: JSON.stringify({on: !!on})
    }).then(function(r){
      if(!r.ok) throw new Error('camera');
      camPowered = !!on;
    });
  }
  function openCam(){
    if(camBusy || (camPowered && camStarted)) return;
    camBusy = true;
    camBadge.textContent = '正在上电…';
    setCamPower(true).then(function(){
      startCam();
      camBadge.textContent = '已供电 · 等待画面';
    }).catch(function(){
      camBadge.textContent = '打开失败';
    }).finally(function(){ camBusy = false; });
  }
  function closeCam(){
    if(camBusy) return;
    camBusy = true;
    stopCam();
    setCamPower(false).then(function(){
      camBadge.textContent = '已关闭 · GPIO40 低';
    }).catch(function(){
      camBadge.textContent = '关闭失败';
    }).finally(function(){ camBusy = false; });
  }

  camOpen.addEventListener('click', openCam);
  camClose.addEventListener('click', closeCam);

  cam.addEventListener('error', function(){
    if(!camPowered) return;
    camBadge.textContent = '无画面 · 请插入 USB 摄像头';
    setTimeout(function(){
      if(camPowered) cam.src = '/stream?' + Date.now();
    }, 2000);
  });
  cam.addEventListener('load', function(){
    if(camPowered){
      cam.style.display = 'block';
      camBadge.textContent = '预览中';
    }
  });

  fetch('/api/status').then(function(r){ return r.json(); }).then(function(j){
    if(j.ssid) document.getElementById('ssidHint').textContent = j.ssid;
    if(typeof j.servo === 'number') setGimbalUi(j.servo);
    camPowered = !!j.camera_powered;
    if(camPowered){
      startCam();
      camBadge.textContent = j.camera_connected ? '预览中' : '已供电 · 等待摄像头';
    }else{
      camBadge.textContent = '未打开';
    }
    setStatus(true, '已连接');
  }).catch(function(){ setStatus(false, '状态获取失败'); });

  setStatus(false, '连接中');
  connectWs();
})();
</script>
</body>
</html>
)HTML";
