#pragma once

// Embedded LAN control UI — flat, responsive, camera-ready layout
static const char kWebPageIndex[] = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#0c0d0f">
<title>Omni Wheel</title>
<style>
:root {
  --bg: #0c0d0f;
  --bg-elev: #14161a;
  --bg-soft: #1a1d23;
  --line: rgba(255,255,255,.08);
  --line-strong: rgba(255,255,255,.16);
  --text: #f2f3f5;
  --muted: rgba(242,243,245,.48);
  --accent: #d4a373;
  --accent-dim: rgba(212,163,115,.18);
  --ok: #3dd68c;
  --err: #ff6b6b;
  --danger: #e85d4c;
  --radius: 18px;
  --shadow: 0 12px 40px rgba(0,0,0,.35);
  --font: "Segoe UI", "PingFang SC", "Hiragino Sans GB", "Microsoft YaHei", sans-serif;
}
* { box-sizing: border-box; margin: 0; padding: 0; }
html, body { height: 100%; }
body {
  font-family: var(--font);
  background:
    radial-gradient(1200px 600px at 10% -10%, rgba(212,163,115,.12), transparent 55%),
    radial-gradient(900px 500px at 100% 0%, rgba(80,120,160,.10), transparent 50%),
    var(--bg);
  color: var(--text);
  -webkit-font-smoothing: antialiased;
  min-height: 100dvh;
  padding: max(16px, env(safe-area-inset-top)) 16px max(20px, env(safe-area-inset-bottom));
}
button { font: inherit; color: inherit; border: 0; background: none; cursor: pointer; }
.shell {
  max-width: 1080px;
  margin: 0 auto;
  display: grid;
  gap: 20px;
}
.top {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 12px;
}
.brand {
  display: grid;
  gap: 2px;
}
.brand strong {
  font-size: clamp(1.15rem, 2.4vw, 1.45rem);
  font-weight: 650;
  letter-spacing: .02em;
}
.brand span {
  font-size: .75rem;
  color: var(--muted);
  letter-spacing: .14em;
  text-transform: uppercase;
}
.pill {
  display: inline-flex;
  align-items: center;
  gap: 8px;
  padding: 8px 12px;
  border-radius: 999px;
  background: var(--bg-elev);
  border: 1px solid var(--line);
  font-size: .78rem;
  color: var(--muted);
  white-space: nowrap;
}
.pill i {
  width: 7px; height: 7px; border-radius: 50%;
  background: var(--ok);
  box-shadow: 0 0 10px rgba(61,214,140,.55);
}
.pill.off i {
  background: var(--err);
  box-shadow: 0 0 10px rgba(255,107,107,.45);
}
.layout {
  display: grid;
  grid-template-columns: 1.15fr .85fr;
  gap: 18px;
  align-items: stretch;
}
@media (max-width: 860px) {
  .layout { grid-template-columns: 1fr; }
}
.panel {
  background: linear-gradient(180deg, rgba(255,255,255,.03), transparent 40%), var(--bg-elev);
  border: 1px solid var(--line);
  border-radius: calc(var(--radius) + 4px);
  box-shadow: var(--shadow);
  padding: 18px;
  min-height: 0;
}
.panel h2 {
  font-size: .72rem;
  font-weight: 600;
  letter-spacing: .16em;
  text-transform: uppercase;
  color: var(--muted);
  margin-bottom: 14px;
}
.camera {
  position: relative;
  aspect-ratio: 16 / 10;
  border-radius: var(--radius);
  background:
    linear-gradient(135deg, rgba(255,255,255,.04), transparent),
    repeating-linear-gradient(0deg, transparent, transparent 18px, rgba(255,255,255,.025) 19px),
    repeating-linear-gradient(90deg, transparent, transparent 18px, rgba(255,255,255,.025) 19px),
    var(--bg-soft);
  border: 1px dashed var(--line-strong);
  overflow: hidden;
  display: grid;
  place-items: center;
}
.camera .placeholder {
  text-align: center;
  padding: 20px;
  max-width: 280px;
}
.camera .placeholder b {
  display: block;
  font-size: 1rem;
  font-weight: 600;
  margin-bottom: 6px;
}
.camera .placeholder p {
  font-size: .85rem;
  color: var(--muted);
  line-height: 1.5;
}
.camera .badge {
  position: absolute;
  top: 12px; left: 12px;
  font-size: .68rem;
  letter-spacing: .12em;
  text-transform: uppercase;
  color: var(--muted);
  background: rgba(0,0,0,.45);
  border: 1px solid var(--line);
  padding: 6px 10px;
  border-radius: 999px;
  backdrop-filter: blur(8px);
}
.controls {
  display: grid;
  gap: 18px;
}
.pad-wrap {
  display: grid;
  justify-items: center;
  gap: 10px;
}
.pad {
  display: grid;
  grid-template-columns: repeat(3, 1fr);
  gap: 10px;
  width: min(260px, 78vw);
  user-select: none;
  touch-action: none;
}
.pad-btn {
  aspect-ratio: 1;
  border-radius: 16px;
  background: var(--bg-soft);
  border: 1px solid var(--line);
  font-size: 1.45rem;
  font-weight: 700;
  color: var(--text);
  display: grid;
  place-items: center;
  transition: background .12s ease, border-color .12s ease, transform .1s ease, color .12s ease;
}
.pad-btn:hover { border-color: var(--line-strong); background: #20242c; }
.pad-btn:active, .pad-btn.held {
  transform: scale(.97);
  background: var(--accent-dim);
  border-color: rgba(212,163,115,.5);
  color: var(--accent);
}
.pad-btn:disabled {
  opacity: 0;
  pointer-events: none;
}
.meta {
  font-size: .78rem;
  color: var(--muted);
  font-variant-numeric: tabular-nums;
}
.rotate {
  display: grid;
  grid-template-columns: 1fr auto 1fr;
  gap: 10px;
  align-items: center;
}
.rot-btn {
  height: 52px;
  border-radius: 14px;
  background: var(--bg-soft);
  border: 1px solid var(--line);
  font-weight: 600;
  transition: background .15s ease, border-color .15s ease, transform .1s ease;
  touch-action: none;
  user-select: none;
}
.rot-btn:hover { border-color: var(--line-strong); background: #20242c; }
.rot-btn:active, .rot-btn.held {
  transform: scale(.985);
  background: var(--accent-dim);
  border-color: rgba(212,163,115,.45);
  color: var(--accent);
}
.rot-label {
  text-align: center;
  font-size: .72rem;
  letter-spacing: .14em;
  text-transform: uppercase;
  color: var(--muted);
}
.actions {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 10px;
}
.btn {
  height: 52px;
  border-radius: 14px;
  font-weight: 650;
  letter-spacing: .02em;
  border: 1px solid var(--line);
  background: var(--bg-soft);
  transition: transform .12s ease, background .15s ease, border-color .15s ease;
}
.btn:hover { border-color: var(--line-strong); }
.btn:active { transform: scale(.985); }
.btn-stop {
  grid-column: 1 / -1;
  background: rgba(232,93,76,.12);
  border-color: rgba(232,93,76,.35);
  color: #ffb4a8;
}
.btn-talk {
  background: var(--accent);
  color: #1a120c;
  border-color: transparent;
}
.btn-talk.on {
  background: var(--danger);
  color: #fff;
  animation: pulse 1.4s ease-in-out infinite;
}
@keyframes pulse {
  0%,100% { box-shadow: 0 0 0 0 rgba(232,93,76,.35); }
  50% { box-shadow: 0 0 0 10px rgba(232,93,76,0); }
}
.hint {
  min-height: 1.1em;
  font-size: .8rem;
  color: var(--muted);
  text-align: center;
}
.hint.ok { color: var(--ok); }
.hint.err { color: var(--err); }
.footer {
  display: flex;
  justify-content: space-between;
  gap: 10px;
  flex-wrap: wrap;
  font-size: .72rem;
  color: var(--muted);
}
</style>
</head>
<body>
  <div class="shell">
    <header class="top">
      <div class="brand">
        <strong>Omni Wheel</strong>
        <span>ESP32-S3 Control Deck</span>
      </div>
      <div class="pill" id="net"><i></i><span id="netText">连接中…</span></div>
    </header>

    <div class="layout">
      <section class="panel">
        <h2>Vision</h2>
        <div class="camera" id="cameraSlot" aria-label="摄像头预览占位">
          <div class="badge">Coming soon</div>
          <div class="placeholder">
            <b>摄像头预览位</b>
            <p>布局已预留。后续接入 MJPEG / WebRTC 流时可直接替换此区域，无需改动控制逻辑。</p>
          </div>
        </div>
      </section>

      <section class="panel controls">
        <h2>Drive</h2>
        <div class="pad-wrap">
          <div class="pad" id="pad" aria-label="方向控制">
            <button type="button" class="pad-btn" disabled aria-hidden="true"></button>
            <button type="button" class="pad-btn" data-dir="fwd" aria-label="前进">▲</button>
            <button type="button" class="pad-btn" disabled aria-hidden="true"></button>
            <button type="button" class="pad-btn" data-dir="left" aria-label="左移">◀</button>
            <button type="button" class="pad-btn" data-dir="stop" aria-label="停止">●</button>
            <button type="button" class="pad-btn" data-dir="right" aria-label="右移">▶</button>
            <button type="button" class="pad-btn" disabled aria-hidden="true"></button>
            <button type="button" class="pad-btn" data-dir="back" aria-label="后退">▼</button>
            <button type="button" class="pad-btn" disabled aria-hidden="true"></button>
          </div>
          <div class="meta" id="twistMeta">按下移动 · 松开停止</div>
        </div>

        <div class="rotate">
          <button type="button" class="rot-btn" id="rotL" aria-label="逆时针旋转">↺ 左转</button>
          <div class="rot-label">Rotate</div>
          <button type="button" class="rot-btn" id="rotR" aria-label="顺时针旋转">右转 ↻</button>
        </div>

        <div class="actions">
          <button type="button" class="btn btn-talk" id="talkBtn">开始喊话</button>
          <button type="button" class="btn" id="talkStopBtn" disabled>停止喊话</button>
          <button type="button" class="btn btn-stop" id="estop">紧急停止</button>
        </div>
        <div class="hint" id="hint"></div>
        <div class="hint" id="micHint" style="margin-top:4px;line-height:1.45;text-align:left"></div>
      </section>
    </div>

    <footer class="footer">
      <span>三轮全向 · 局域网控制</span>
      <span id="audioInfo">音频 16 kHz PCM</span>
    </footer>
  </div>

<script>
(function () {
  var SAMPLE_RATE = 16000;
  var net = document.getElementById('net');
  var netText = document.getElementById('netText');
  var hint = document.getElementById('hint');
  var twistMeta = document.getElementById('twistMeta');
  var talkBtn = document.getElementById('talkBtn');
  var talkStopBtn = document.getElementById('talkStopBtn');

  // 轴对调：左右箭头不再走前后；旋转符号取反；◀▶ 再对调
  var DIRS = {
    fwd:   { vx: 1,  vy: 0  },
    back:  { vx: -1, vy: 0  },
    left:  { vx: 0,  vy: 1  },
    right: { vx: 0,  vy: -1 }
  };

  var state = { vx: 0, vy: 0, omega: 0, talking: false, activeDir: null };
  var audioCtx = null, mediaStream = null, processor = null, source = null;
  var audioAbort = null, pcmQueue = [], sending = false;

  function setHint(text, type) {
    hint.textContent = text || '';
    hint.className = 'hint' + (type ? ' ' + type : '');
  }

  function postJSON(url, obj) {
    return fetch(url, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(obj)
    }).then(function (r) {
      if (!r.ok) throw new Error('http ' + r.status);
      return r.json().catch(function () { return {}; });
    });
  }

  function sendDrive(forceStop) {
    var body = forceStop
      ? { stop: true }
      : { vx: +state.vx.toFixed(3), vy: +state.vy.toFixed(3), omega: +state.omega.toFixed(3) };
    return postJSON('/api/drive', body).catch(function () {});
  }

  function updateMeta() {
    var label = state.activeDir
      ? ({ fwd: '前进', back: '后退', left: '左移', right: '右移' }[state.activeDir] || state.activeDir)
      : (state.omega < 0 ? '左转' : state.omega > 0 ? '右转' : '停止');
    twistMeta.textContent = label +
      ' · vx ' + state.vx.toFixed(0) +
      ' · vy ' + state.vy.toFixed(0) +
      ' · ω ' + state.omega.toFixed(0);
  }

  function applyMotion() {
    updateMeta();
    if (state.vx === 0 && state.vy === 0 && state.omega === 0) {
      sendDrive(true);
    } else {
      sendDrive(false);
    }
  }

  function startDir(dir, btn) {
    if (!DIRS[dir]) return;
    state.activeDir = dir;
    state.vx = DIRS[dir].vx;
    state.vy = DIRS[dir].vy;
    if (btn) btn.classList.add('held');
    applyMotion();
  }

  function endDir(btn) {
    if (btn) btn.classList.remove('held');
    state.activeDir = null;
    state.vx = 0;
    state.vy = 0;
    applyMotion();
  }

  function bindHold(el, onStart, onEnd) {
    var pid = null;
    function start(e) {
      e.preventDefault();
      if (pid !== null) return;
      pid = e.pointerId;
      try { el.setPointerCapture(e.pointerId); } catch (err) {}
      onStart(e);
    }
    function end(e) {
      if (pid === null) return;
      if (e && e.pointerId !== undefined && e.pointerId !== pid) return;
      pid = null;
      onEnd(e);
    }
    el.addEventListener('pointerdown', start);
    el.addEventListener('pointerup', end);
    el.addEventListener('pointercancel', end);
    el.addEventListener('lostpointercapture', end);
  }

  Array.prototype.forEach.call(document.querySelectorAll('.pad-btn[data-dir]'), function (btn) {
    var dir = btn.getAttribute('data-dir');
    if (dir === 'stop') {
      btn.addEventListener('click', function () {
        state.activeDir = null;
        state.vx = state.vy = state.omega = 0;
        Array.prototype.forEach.call(document.querySelectorAll('.pad-btn.held, .rot-btn.held'), function (b) {
          b.classList.remove('held');
        });
        applyMotion();
        setHint('已停止', 'ok');
      });
      return;
    }
    bindHold(btn,
      function () { startDir(dir, btn); },
      function () { endDir(btn); }
    );
  });

  bindHold(document.getElementById('rotL'),
    function () {
      document.getElementById('rotL').classList.add('held');
      state.omega = -1;
      applyMotion();
    },
    function () {
      document.getElementById('rotL').classList.remove('held');
      state.omega = 0;
      applyMotion();
    }
  );
  bindHold(document.getElementById('rotR'),
    function () {
      document.getElementById('rotR').classList.add('held');
      state.omega = 1;
      applyMotion();
    },
    function () {
      document.getElementById('rotR').classList.remove('held');
      state.omega = 0;
      applyMotion();
    }
  );

  // 键盘：按下运行，松开停止
  var keyMap = {
    ArrowUp: 'fwd', w: 'fwd', W: 'fwd',
    ArrowDown: 'back', s: 'back', S: 'back',
    ArrowLeft: 'left', a: 'left', A: 'left',
    ArrowRight: 'right', d: 'right', D: 'right'
  };
  var keyHeld = {};
  window.addEventListener('keydown', function (e) {
    if (e.repeat) return;
    if (e.key === 'q' || e.key === 'Q') {
      keyHeld.rotL = true;
      document.getElementById('rotL').classList.add('held');
      state.omega = -1;
      applyMotion();
      return;
    }
    if (e.key === 'e' || e.key === 'E') {
      keyHeld.rotR = true;
      document.getElementById('rotR').classList.add('held');
      state.omega = 1;
      applyMotion();
      return;
    }
    var dir = keyMap[e.key];
    if (!dir || keyHeld[dir]) return;
    keyHeld[dir] = true;
    var btn = document.querySelector('.pad-btn[data-dir="' + dir + '"]');
    startDir(dir, btn);
  });
  window.addEventListener('keyup', function (e) {
    if (e.key === 'q' || e.key === 'Q') {
      keyHeld.rotL = false;
      document.getElementById('rotL').classList.remove('held');
      if (!keyHeld.rotR) state.omega = 0;
      applyMotion();
      return;
    }
    if (e.key === 'e' || e.key === 'E') {
      keyHeld.rotR = false;
      document.getElementById('rotR').classList.remove('held');
      if (!keyHeld.rotL) state.omega = 0;
      applyMotion();
      return;
    }
    var dir = keyMap[e.key];
    if (!dir || !keyHeld[dir]) return;
    keyHeld[dir] = false;
    var btn = document.querySelector('.pad-btn[data-dir="' + dir + '"]');
    endDir(btn);
  });

  document.getElementById('estop').addEventListener('click', function () {
    state.activeDir = null;
    state.vx = state.vy = state.omega = 0;
    Array.prototype.forEach.call(document.querySelectorAll('.pad-btn.held, .rot-btn.held'), function (b) {
      b.classList.remove('held');
    });
    applyMotion();
    setHint('已紧急停止', 'ok');
  });

  function floatTo16(input) {
    var out = new Int16Array(input.length);
    for (var i = 0; i < input.length; i++) {
      var s = Math.max(-1, Math.min(1, input[i]));
      out[i] = (s < 0 ? s * 0x8000 : s * 0x7fff) | 0;
    }
    return out;
  }

  function downsample(float32, fromRate, toRate) {
    if (fromRate === toRate) return float32;
    var ratio = fromRate / toRate;
    var newLen = Math.floor(float32.length / ratio);
    var result = new Float32Array(newLen);
    for (var i = 0; i < newLen; i++) {
      result[i] = float32[Math.floor(i * ratio)];
    }
    return result;
  }

  async function pumpAudio() {
    if (sending) return;
    sending = true;
    audioAbort = new AbortController();
    try {
      while (state.talking) {
        if (!pcmQueue.length) {
          await new Promise(function (r) { setTimeout(r, 15); });
          continue;
        }
        var chunk = pcmQueue.shift();
        var res = await fetch('/api/audio', {
          method: 'POST',
          headers: { 'Content-Type': 'application/octet-stream' },
          body: chunk,
          signal: audioAbort.signal
        });
        if (!res.ok) throw new Error('audio ' + res.status);
      }
    } catch (e) {
      if (state.talking && !(audioAbort && audioAbort.signal.aborted)) {
        setHint('喊话中断', 'err');
        stopTalk(true);
      }
    } finally {
      sending = false;
      pcmQueue = [];
    }
  }

  function micBlockedReason() {
    var host = location.hostname;
    var local =
      host === 'localhost' ||
      host === '127.0.0.1' ||
      host === '[::1]';
    if (!window.isSecureContext && !local) {
      return 'browser_http';
    }
    if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) {
      return 'no_api';
    }
    return '';
  }

  function explainMicError(err) {
    var name = (err && err.name) || '';
    var msg = (err && err.message) || String(err || '');
    if (err === 'browser_http' || name === 'browser_http') {
      return '浏览器禁止在 http://局域网IP 下使用麦克风。Chrome 打开 chrome://flags/#unsafely-treat-insecure-origin-as-secure ，把本页地址（如 http://' +
        location.host +
        '）加进去并 Relaunch，或改用 localhost 转发。';
    }
    if (err === 'no_api' || name === 'no_api') {
      return '当前浏览器不支持麦克风 API，请换 Chrome / Edge。';
    }
    if (err === 'device_busy' || name === 'device_busy') {
      return '设备扬声器会话忙，请先点「停止喊话」再试。';
    }
    if (name === 'NotAllowedError' || name === 'PermissionDeniedError') {
      return '麦克风权限被拒绝，请在浏览器地址栏允许麦克风后重试。';
    }
    if (name === 'NotFoundError' || name === 'DevicesNotFoundError') {
      return '未检测到麦克风设备。';
    }
    if (name === 'NotReadableError' || name === 'TrackStartError') {
      return '麦克风被其他应用占用。';
    }
    return '无法开始喊话：' + (name || msg || '未知错误');
  }

  async function startTalk() {
    if (state.talking) return;
    var pre = micBlockedReason();
    if (pre) {
      setHint(explainMicError(pre), 'err');
      return;
    }
    try {
      // 先拿麦克风，避免设备端先开 I2S 后网页失败留下“忙”
      mediaStream = await navigator.mediaDevices.getUserMedia({
        audio: { echoCancellation: true, noiseSuppression: true, channelCount: 1 },
        video: false
      });

      var boot = await fetch('/api/audio/start', { method: 'POST' });
      if (!boot.ok) {
        var e = new Error('device_busy');
        e.name = 'device_busy';
        throw e;
      }

      audioCtx = new (window.AudioContext || window.webkitAudioContext)();
      if (audioCtx.state === 'suspended') {
        await audioCtx.resume();
      }
      source = audioCtx.createMediaStreamSource(mediaStream);
      processor = audioCtx.createScriptProcessor(2048, 1, 1);
      processor.onaudioprocess = function (ev) {
        if (!state.talking) return;
        var input = ev.inputBuffer.getChannelData(0);
        var ds = downsample(input, audioCtx.sampleRate, SAMPLE_RATE);
        var pcm = floatTo16(ds);
        pcmQueue.push(pcm.buffer.slice(0));
        if (pcmQueue.length > 12) pcmQueue.shift();
      };
      var mute = audioCtx.createGain();
      mute.gain.value = 0;
      source.connect(processor);
      processor.connect(mute);
      mute.connect(audioCtx.destination);

      state.talking = true;
      talkBtn.classList.add('on');
      talkBtn.textContent = '喊话中…';
      talkStopBtn.disabled = false;
      setHint('正在采集麦克风并推流到扬声器', 'ok');
      pumpAudio();
    } catch (e) {
      setHint(explainMicError(e), 'err');
      stopTalk(true);
    }
  }

  async function stopTalk(silent) {
    state.talking = false;
    talkBtn.classList.remove('on');
    talkBtn.textContent = '开始喊话';
    talkStopBtn.disabled = true;
    if (audioAbort) { try { audioAbort.abort(); } catch (e) {} }
    pcmQueue = [];
    if (processor) { try { processor.disconnect(); } catch (e) {} processor = null; }
    if (source) { try { source.disconnect(); } catch (e) {} source = null; }
    if (audioCtx) { try { audioCtx.close(); } catch (e) {} audioCtx = null; }
    if (mediaStream) {
      mediaStream.getTracks().forEach(function (t) { t.stop(); });
      mediaStream = null;
    }
    try { await fetch('/api/audio/stop', { method: 'POST' }); } catch (e) {}
    if (!silent) setHint('喊话已停止', 'ok');
  }

  talkBtn.addEventListener('click', function () {
    if (state.talking) stopTalk(false);
    else startTalk();
  });
  talkStopBtn.addEventListener('click', function () { stopTalk(false); });

  // Keepalive while a direction / rotate key is held
  setInterval(function () {
    if (state.vx !== 0 || state.vy !== 0 || state.omega !== 0) sendDrive(false);
  }, 180);

  function refresh() {
    fetch('/api/status').then(function (r) {
      if (!r.ok) throw new Error();
      return r.json();
    }).then(function (d) {
      net.classList.remove('off');
      netText.textContent = d.ip ? ('IP ' + d.ip) : '已连接';
      if (d.audio_hz) {
        document.getElementById('audioInfo').textContent = '音频 ' + d.audio_hz + ' Hz PCM';
        SAMPLE_RATE = d.audio_hz;
      }
    }).catch(function () {
      net.classList.add('off');
      netText.textContent = '离线';
    });
  }
  (function showMicPolicy() {
    var el = document.getElementById('micHint');
    if (!el) return;
    var pre = micBlockedReason();
    if (pre === 'browser_http') {
      el.innerHTML = '喊话需要麦克风权限。当前是 <b>HTTP 局域网地址</b>，多数浏览器会直接拦截。可在 Chrome 设置 <code>unsafely-treat-insecure-origin-as-secure</code> 加入 <code>' +
        location.origin + '</code> 后重启浏览器。';
    }
  })();

  refresh();
  setInterval(refresh, 3000);

  window.addEventListener('pagehide', function () {
    sendDrive(true);
    stopTalk(true);
  });
})();
</script>
</body>
</html>)HTML";
