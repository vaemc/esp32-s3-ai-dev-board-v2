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
  display:grid;grid-template-columns:repeat(5,1fr);gap:8px;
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
.hint b{color:rgba(232,238,244,.82);font-weight:600}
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
/* ── WS2812B 灯珠 ─────────────────────────────────────────── */
.led-shell{display:grid;gap:14px}
@media (min-width:860px){.led-shell{grid-template-columns:1.02fr .98fr;align-items:start}}
.led-card{
  background:linear-gradient(180deg,rgba(23,32,41,.96),rgba(14,20,27,.96));
  border:1px solid var(--line);border-radius:14px;padding:16px;display:grid;gap:14px;
  box-shadow:inset 0 1px 0 rgba(255,255,255,.04);
}
.led-head{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap}
.led-label{font-size:.72rem;letter-spacing:.12em;text-transform:uppercase;color:var(--muted);font-weight:600}
.led-label b{color:var(--accent2);font-weight:650;letter-spacing:0}
.led-tools{display:flex;gap:6px}
.led-tools .btn{padding:7px 10px;font-size:.76rem;border-radius:9px}
.led-tiles{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.led-tile{
  position:relative;display:grid;justify-items:center;gap:9px;padding:16px 10px 13px;
  border-radius:14px;border:1px solid var(--line);background:rgba(255,255,255,.025);
  transition:background .15s,border-color .15s,box-shadow .15s,transform .12s;
}
.led-tile:hover{background:rgba(255,255,255,.055)}
.led-tile:active{transform:scale(.985)}
.led-tile.sel{border-color:rgba(62,207,191,.5);background:rgba(62,207,191,.075);box-shadow:inset 0 0 0 1px rgba(62,207,191,.22)}
.led-orb{
  width:56px;height:56px;border-radius:50%;background:#141a21;
  transition:background .2s,box-shadow .2s;
  box-shadow:inset 0 6px 12px rgba(255,255,255,.10),inset 0 -9px 16px rgba(0,0,0,.38);
}
.led-tile-name{font-size:.88rem;font-weight:650}
.led-tile-sub{font-size:.72rem;color:var(--muted);font-variant-numeric:tabular-nums;text-align:center}
.led-check{
  position:absolute;top:8px;right:8px;width:20px;height:20px;border-radius:50%;
  border:1px solid var(--line2);background:rgba(10,15,20,.55);color:transparent;
  display:grid;place-items:center;font-size:.68rem;font-weight:700;transition:.15s;
}
.led-tile.sel .led-check{background:var(--accent);border-color:var(--accent);color:#062622}
.led-modes{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}
@media (max-width:430px){.led-modes{grid-template-columns:repeat(3,1fr)}}
.mode-chip{
  display:grid;justify-items:center;gap:6px;padding:10px 4px;border-radius:12px;
  border:1px solid var(--line);background:rgba(255,255,255,.025);color:var(--muted);
  font-size:.74rem;font-weight:600;transition:.15s;
}
.mode-chip svg{width:18px;height:18px;fill:none;stroke:currentColor;stroke-width:1.6;stroke-linecap:round;stroke-linejoin:round}
.mode-chip:hover{background:rgba(255,255,255,.06);color:var(--text)}
.mode-chip.active{
  background:linear-gradient(180deg,rgba(62,207,191,.2),rgba(62,207,191,.06));
  border-color:rgba(62,207,191,.42);color:var(--accent2);
  box-shadow:0 8px 20px rgba(62,207,191,.12),inset 0 0 0 1px rgba(62,207,191,.14);
}
.mode-chip.off.active{
  background:linear-gradient(180deg,rgba(255,122,89,.18),rgba(255,122,89,.05));
  border-color:rgba(255,122,89,.4);color:var(--rev);box-shadow:0 8px 20px rgba(255,122,89,.12);
}
.led-tip{font-size:.74rem;line-height:1.6;color:var(--muted)}
.led-tip b{color:rgba(232,238,244,.8);font-weight:600}
.wheel-head{display:flex;align-items:center;justify-content:space-between;gap:10px}
.hex-readout{
  font-size:.78rem;font-variant-numeric:tabular-nums;font-weight:650;color:var(--accent2);
  padding:4px 10px;border-radius:8px;background:rgba(255,255,255,.055);border:1px solid var(--line);
}
.wheel-box{display:grid;place-items:center}
#ledWheel{
  width:100%;max-width:288px;aspect-ratio:1;border-radius:50%;
  touch-action:none;cursor:crosshair;
}
#ledWheel:focus-visible{outline:none;box-shadow:0 0 0 3px rgba(62,207,191,.35);border-radius:50%}
.led-presets{display:flex;flex-wrap:wrap;gap:11px}
.led-dot{
  width:26px;height:26px;border-radius:50%;transition:transform .12s,box-shadow .15s;
  box-shadow:inset 0 0 0 1px rgba(255,255,255,.16);
}
.led-dot:hover{transform:translateY(-2px) scale(1.08)}
.led-dot.active{box-shadow:inset 0 0 0 1px rgba(255,255,255,.24),0 0 0 2px #0c1218,0 0 0 4px var(--accent)}
.led-divider{height:1px;background:var(--line)}
.slider-head{display:flex;align-items:center;justify-content:space-between;margin-bottom:7px}
.slider-head output{font-variant-numeric:tabular-nums;color:var(--accent2);font-weight:650;font-size:.82rem}
.led-card input[type=range]{
  background:linear-gradient(90deg,var(--fill-color,var(--accent)) var(--fill,50%),rgba(255,255,255,.08) var(--fill,50%));
}
.led-card input[type=range]::-webkit-slider-thumb{background:#fff;border:2px solid var(--accent);box-shadow:0 2px 10px rgba(0,0,0,.5)}
@media (max-width:560px){
  .tabs{gap:4px}.tab{padding:11px 4px;font-size:.78rem}
  .led-tools .btn{padding:6px 8px;font-size:.72rem}
}
/* ── 音频 ─────────────────────────────────────────────────── */
.audio-shell{display:grid;gap:12px}
@media (min-width:720px){.audio-shell{grid-template-columns:1fr 1fr;align-items:stretch}}
.audio-card{
  background:linear-gradient(180deg,rgba(23,32,41,.96),rgba(14,20,27,.96));
  border:1px solid var(--line);border-radius:14px;padding:16px;display:grid;gap:14px;align-content:start;
  box-shadow:inset 0 1px 0 rgba(255,255,255,.04);
}
.audio-steps{list-style:none;display:grid;gap:10px}
.audio-steps li{display:flex;gap:12px;align-items:flex-start;color:var(--text);font-size:.9rem;line-height:1.5}
.audio-steps b{color:var(--accent2);font-weight:650}
.audio-num{
  flex:0 0 28px;height:28px;border-radius:50%;display:grid;place-items:center;
  background:rgba(62,207,191,.14);color:var(--accent2);font-weight:700;font-size:.8rem;
  border:1px solid rgba(62,207,191,.28);
}
.btn.play{
  width:100%;padding:14px 12px;font-size:1rem;
  background:linear-gradient(180deg,rgba(62,207,191,.28),rgba(62,207,191,.10));
  color:var(--accent2);border:1px solid rgba(62,207,191,.38);
}
.btn.play:disabled{opacity:.45;cursor:not-allowed}
</style>
</head>
<body>
<div class="wrap">
  <header class="hero">
    <div class="brand">
      <em>ESP32-S3 AI Dev Board</em>
      <h1>综合测试台</h1>
      <p>电机 · 舵机 · USB 摄像头 · WS2812B 灯珠 · 音频</p>
    </div>
    <div class="badge"><span class="dot" id="aliveDot"></span><span id="aliveText">连接中…</span></div>
  </header>

  <nav class="tabs" role="tablist">
    <button class="tab active" data-tab="motors" role="tab">电机</button>
    <button class="tab" data-tab="servos" role="tab">舵机</button>
    <button class="tab" data-tab="camera" role="tab">摄像头</button>
    <button class="tab" data-tab="led" role="tab">灯珠</button>
    <button class="tab" data-tab="audio" role="tab">音频</button>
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
      <span id="camStatus">未供电</span>
    </div>
    <div class="actions" style="margin-bottom:12px">
      <button class="btn fwd" id="camOpen" type="button">打开摄像头</button>
      <button class="btn ghost" id="camClose" type="button">关闭摄像头</button>
    </div>
    <p class="hint" style="margin:0 0 12px">摄像头 5V 由 MOS 管控制：点「打开」把 <b>GPIO40</b> 拉高供电。<b>不用时请关掉</b>，拉低 GPIO40 断电，避免摄像头发烫。</p>
    <div class="cam-stage">
      <img id="camImg" alt="camera stream" style="display:none">
      <div class="cam-empty" id="camEmpty">
        <strong>摄像头未打开</strong>
        <div>点「打开摄像头」拉高 GPIO40 供电；不用请关闭，防止发烫<br>DM→GPIO19 · DP→GPIO20 · 电源开关 GPIO40</div>
      </div>
    </div>
  </section>

  <section class="panel" id="panel-led">
    <div class="panel-head">
      <h2>WS2812B 灯珠</h2>
      <span>GPIO 39 · 2 颗 · 各自独立控色</span>
    </div>
    <div class="led-shell">
      <div class="led-card">
        <div class="led-head">
          <span class="led-label">灯珠选择 · 已选 <b id="ledSelCount">2</b>/2</span>
          <div class="led-tools">
            <button class="btn ghost" id="ledSelectAll" type="button">全选</button>
            <button class="btn ghost" id="ledInvert" type="button">反选</button>
            <button class="btn ghost" id="ledClear" type="button">清空</button>
          </div>
        </div>
        <div class="led-tiles" id="ledTiles"></div>
        <div class="led-modes" id="ledModes">
          <button type="button" class="mode-chip" data-led-mode="static" title="静态常亮">
            <svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="4"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3M4.9 4.9l2.1 2.1M17 17l2.1 2.1M19.1 4.9L17 7M7 17l-2.1 2.1"/></svg><span>静态</span>
          </button>
          <button type="button" class="mode-chip" data-led-mode="breathing" title="亮度正弦起伏">
            <svg viewBox="0 0 24 24"><path d="M3 8h9a3 3 0 1 0-3-3"/><path d="M3 12h13a3 3 0 1 1-3 3"/><path d="M3 16h5"/></svg><span>呼吸</span>
          </button>
          <button type="button" class="mode-chip" data-led-mode="rainbow" title="色相循环">
            <svg viewBox="0 0 24 24"><path d="M3 18a9 9 0 0 1 18 0"/><path d="M6.5 18a5.5 5.5 0 0 1 11 0"/><path d="M10 18a2 2 0 0 1 4 0"/></svg><span>彩虹</span>
          </button>
          <button type="button" class="mode-chip" data-led-mode="blink" title="亮灭方波">
            <svg viewBox="0 0 24 24"><path d="M12 3.5l1.7 4.3 4.3 1.7-4.3 1.7L12 15.5l-1.7-4.3L6 9.5l4.3-1.7z"/><path d="M18.5 15.5l.8 2 2 .8-2 .8-.8 2-.8-2-2-.8 2-.8z"/></svg><span>闪烁</span>
          </button>
          <button type="button" class="mode-chip" data-led-mode="fade" title="渐明渐暗">
            <svg viewBox="0 0 24 24"><path d="M3 14c2.2-6 4.4-6 6.6 0s4.4 6 6.6 0"/><path d="M3 8c2.2-6 4.4-6 6.6 0" opacity=".45"/></svg><span>渐变</span>
          </button>
          <button type="button" class="mode-chip" data-led-mode="random" title="随机换色">
            <svg viewBox="0 0 24 24"><rect x="4" y="4" width="16" height="16" rx="4.5"/><circle cx="9" cy="9" r="1" fill="currentColor" stroke="none"/><circle cx="15" cy="15" r="1" fill="currentColor" stroke="none"/><circle cx="15" cy="9" r="1" fill="currentColor" stroke="none"/></svg><span>随机</span>
          </button>
          <button type="button" class="mode-chip off" data-led-mode="off" title="关闭">
            <svg viewBox="0 0 24 24"><path d="M12 3v8"/><path d="M7.4 6.6a7.5 7.5 0 1 0 9.2 0"/></svg><span>关闭</span>
          </button>
        </div>
        <p class="led-tip">点击灯珠 = <b>选中</b>，再点一次 <b>取消</b>。颜色、模式、亮度、速度只作用于<b>已选灯珠</b>，所以可以给两颗灯珠配不同颜色。</p>
      </div>

      <div class="led-card">
        <div class="wheel-head">
          <span class="led-label">色轮 · Hue / Sat</span>
          <span class="hex-readout" id="ledHex">#0000FF</span>
        </div>
        <div class="wheel-box">
          <canvas id="ledWheel" role="slider" tabindex="0" aria-label="色轮选择颜色"></canvas>
        </div>
        <div>
          <div class="slider-head" style="margin-bottom:9px"><span class="led-label">预设颜色</span></div>
          <div class="led-presets" id="ledPresets">
            <button class="led-dot" data-rgb="255,0,0" style="background:#ff0000" title="红"></button>
            <button class="led-dot" data-rgb="0,255,0" style="background:#00ff00" title="绿"></button>
            <button class="led-dot" data-rgb="0,0,255" style="background:#0000ff" title="蓝"></button>
            <button class="led-dot" data-rgb="255,255,255" style="background:#ffffff" title="白"></button>
            <button class="led-dot" data-rgb="255,255,0" style="background:#ffff00" title="黄"></button>
            <button class="led-dot" data-rgb="0,255,255" style="background:#00ffff" title="青"></button>
            <button class="led-dot" data-rgb="255,0,255" style="background:#ff00ff" title="紫"></button>
            <button class="led-dot" data-rgb="255,0,85" style="background:#ff0055" title="粉"></button>
          </div>
        </div>
        <div class="led-divider"></div>
        <div>
          <div class="slider-head"><span class="led-label">亮度</span><output id="ledBrightnessOut">30%</output></div>
          <input type="range" min="0" max="100" value="30" id="ledBrightness">
        </div>
        <div>
          <div class="slider-head"><span class="led-label">速度</span><output id="ledSpeedOut">50%</output></div>
          <input type="range" min="0" max="100" value="50" id="ledSpeed">
        </div>
      </div>
    </div>
  </section>

  <section class="panel" id="panel-audio">
    <div class="panel-head">
      <h2>音频</h2>
      <span id="audioState">空闲</span>
    </div>
    <div class="audio-shell">
      <div class="audio-card">
        <span class="led-label">麦克风 / 扬声器</span>
        <ol class="audio-steps">
          <li><span class="audio-num">1</span><div><b>长按</b>板子上的 <b>IO0</b>（BOOT）按键开始录音</div></li>
          <li><span class="audio-num">2</span><div><b>松开</b>后自动播放刚才录下的声音</div></li>
          <li><span class="audio-num">3</span><div>用来测试麦克风和扬声器（最长约 8 秒）</div></li>
        </ol>
        <p class="hint">MIC GPIO18/8/3 · 喇叭 GPIO9/10/11 · 功放 CTRL GPIO12。录音回放不经过网页，直接按板载按键即可。</p>
      </div>
      <div class="audio-card">
        <span class="led-label">内置测试音 · test.wav</span>
        <p class="hint" style="margin:0">点播放，扬声器会说出 <b>「欢迎使用ESP32 AI开发板」</b>（16 kHz WAV，由 test.mp3 转换后嵌入）。</p>
        <button class="btn play" id="audioPlayMp3" type="button">播放测试音</button>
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

/* ════════ WS2812B 灯珠（2 颗，独立控色） ════════ */
const LED_COUNT=2;
const ledModes={static:['静态','常亮'],breathing:['呼吸','亮度起伏'],rainbow:['彩虹','色相循环'],blink:['闪烁','亮灭'],fade:['渐变','渐明渐暗'],random:['随机','随机换色'],off:['关闭','已关闭']};
state.leds=[{mode:'static',r:0,g:0,b:255,brightness:30,speed:50},
            {mode:'static',r:0,g:255,b:0,brightness:30,speed:50}];
const ledSel=[true,true];

function selectedIds(){return ledSel.map((s,i)=>s?i:-1).filter(i=>i>=0);}
function ledFocus(){const i=ledSel.findIndex(Boolean);return i<0?0:i;}

function ledTileHtml(i){
  const l=state.leds[i];
  const on=l.mode!=='off';
  const k=on?l.brightness/100:0;
  const dr=Math.round(l.r*k),dg=Math.round(l.g*k),db=Math.round(l.b*k);
  const rgb=`rgb(${dr},${dg},${db})`;
  const orbStyle=on
    ?`background:${rgb};box-shadow:0 0 22px rgba(${dr},${dg},${db},.55),inset 0 6px 12px rgba(255,255,255,.18),inset 0 -9px 16px rgba(0,0,0,.35)`
    :'background:#141a21;box-shadow:inset 0 0 0 1px rgba(255,255,255,.05)';
  const sub=on?`${(ledModes[l.mode]||['',''])[0]} · ${rgbToHex(l.r,l.g,l.b).toUpperCase()}`:'已关闭';
  return `<button type="button" class="led-tile${ledSel[i]?' sel':''}" data-led="${i}">
    <span class="led-check">✓</span>
    <span class="led-orb" style="${orbStyle}"></span>
    <span class="led-tile-name">灯珠 ${i+1}</span>
    <span class="led-tile-sub">${sub}</span>
  </button>`;
}

function renderLeds(){
  const root=$('#ledTiles');
  if(!root) return;
  root.innerHTML=Array.from({length:LED_COUNT},(_,i)=>ledTileHtml(i)).join('');
  root.querySelectorAll('[data-led]').forEach(btn=>{
    btn.onclick=()=>{
      const i=+btn.dataset.led;
      ledSel[i]=!ledSel[i];
      renderLeds();
    };
  });
  const f=state.leds[ledFocus()];
  const anySel=selectedIds().length>0;
  $('#ledSelCount').textContent=selectedIds().length;
  $$('#ledModes [data-led-mode]').forEach(b=>b.classList.toggle('active',anySel&&b.dataset.ledMode===f.mode));
  $('#ledHex').textContent=rgbToHex(f.r,f.g,f.b).toUpperCase();
  $$('#ledPresets .led-dot').forEach(d=>{
    const c=d.dataset.rgb.split(',').map(Number);
    d.classList.toggle('active',c[0]===f.r&&c[1]===f.g&&c[2]===f.b);
  });
  setLedRange('ledBrightness',f.brightness);
  setLedRange('ledSpeed',f.speed);
  const cv=$('#ledWheel');
  if(cv) cv.setAttribute('aria-valuetext',rgbToHex(f.r,f.g,f.b).toUpperCase());
  ensureWheel();
}

function setLedRange(id,val){
  const el=$('#'+id);
  if(!el) return;
  el.value=val;
  el.style.setProperty('--fill',val+'%');
  if(id==='ledBrightness'){
    const f=state.leds[ledFocus()];
    el.style.setProperty('--fill-color',rgbToHex(f.r,f.g,f.b));
  }
  $(id==='ledBrightness'?'#ledBrightnessOut':'#ledSpeedOut').textContent=val+'%';
}

/** 把 patch 应用到所有已选灯珠 */
function patchSelected(patch,immediate){
  const ids=selectedIds();
  if(!ids.length){toast('请先选择灯珠');renderLeds();return false;}
  ids.forEach(i=>Object.assign(state.leds[i],patch));
  renderLeds();
  scheduleLedPush(immediate);
  return true;
}

function applyLedColor(r,g,b){
  const patch={r,g,b};
  if(state.leds[ledFocus()].mode==='off') patch.mode='static';
  patchSelected(patch,false);
}

/* 指令下发：拖动时限流，灯珠跟手又不刷爆 HTTP */
let ledBusy=false,ledQueued=false,ledPushAt=0,ledPushTimer=0,ledDirtyUntil=0;

async function pushLed(){
  if(ledBusy){ledQueued=true;return;}
  const ids=selectedIds();
  if(!ids.length) return;
  ledBusy=true;ledPushAt=Date.now();
  try{
    // 每颗灯珠单独下发自己的状态，互不覆盖（独立控色）
    await Promise.all(ids.map(i=>{
      const l=state.leds[i];
      return api('/api/led',{id:i,mode:l.mode,r:l.r,g:l.g,b:l.b,brightness:l.brightness,speed:l.speed});
    }));
  }catch(e){toast('灯珠指令失败')}
  finally{
    ledBusy=false;
    if(ledQueued){ledQueued=false;pushLed();}
  }
}

function scheduleLedPush(immediate){
  ledDirtyUntil=Date.now()+2000;
  if(immediate){
    clearTimeout(ledPushTimer);ledPushTimer=0;
    return pushLed();
  }
  if(ledPushTimer) return;
  const wait=Math.max(0,110-(Date.now()-ledPushAt));
  ledPushTimer=setTimeout(()=>{ledPushTimer=0;pushLed()},wait);
}

function hexToRgb(h){const n=parseInt(h.slice(1),16);return[(n>>16)&255,(n>>8)&255,n&255];}
function rgbToHex(r,g,b){return '#'+[r,g,b].map(x=>Math.max(0,Math.min(255,Math.round(x))).toString(16).padStart(2,'0')).join('');}
function rgbToHsv(r,g,b){
  r/=255;g/=255;b/=255;
  const max=Math.max(r,g,b),min=Math.min(r,g,b),d=max-min;
  let h=0;
  if(d>0){
    if(max===r) h=((g-b)/d)%6;
    else if(max===g) h=(b-r)/d+2;
    else h=(r-g)/d+4;
    h*=60;
    if(h<0) h+=360;
  }
  return [h,max===0?0:d/max,max];
}
function hsvToRgb(h,s,v){
  h=((h%360)+360)%360;
  const c=v*s,x=c*(1-Math.abs((h/60)%2-1)),m=v-c;
  let r=0,g=0,b=0;
  if(h<60){r=c;g=x}
  else if(h<120){r=x;g=c}
  else if(h<180){g=c;b=x}
  else if(h<240){g=x;b=c}
  else if(h<300){r=x;b=c}
  else{r=c;b=x}
  return [Math.round((r+m)*255),Math.round((g+m)*255),Math.round((b+m)*255)];
}

/* ── 色轮（Canvas：环向色相 + 径向饱和度） ── */
const wheel={canvas:null,ctx:null,base:null,px:0,dpr:1};

function paintWheel(base,px,dpr){
  const ctx=base.getContext('2d');
  const img=ctx.createImageData(px,px);
  const data=img.data;
  const cx=px/2,cy=px/2,R=px/2-1.5*dpr;
  const edge=Math.max(1,1.4*dpr);
  for(let y=0;y<px;y++){
    const dy=y+0.5-cy;
    for(let x=0;x<px;x++){
      const dx=x+0.5-cx;
      const dist=Math.sqrt(dx*dx+dy*dy);
      if(dist>R+edge) continue;
      let alpha=1;
      if(dist>R-edge) alpha=Math.max(0,Math.min(1,(R+edge-dist)/(edge*2)));
      const hue=((Math.atan2(dy,dx)*180/Math.PI)+90+360)%360;
      const sat=Math.min(1,dist/R);
      const [r,g,b]=hsvToRgb(hue,sat,1);
      const i=(y*px+x)*4;
      data[i]=r;data[i+1]=g;data[i+2]=b;data[i+3]=Math.round(alpha*255);
    }
  }
  ctx.putImageData(img,0,0);
  ctx.beginPath();
  ctx.arc(cx,cy,R,0,Math.PI*2);
  ctx.strokeStyle='rgba(255,255,255,.10)';
  ctx.lineWidth=Math.max(1,dpr);
  ctx.stroke();
}

function drawWheel(){
  if(!wheel.ctx||!wheel.base) return;
  const ctx=wheel.ctx,px=wheel.px,dpr=wheel.dpr;
  ctx.clearRect(0,0,px,px);
  ctx.drawImage(wheel.base,0,0);
  const f=state.leds[ledFocus()];
  const [h,s]=rgbToHsv(f.r,f.g,f.b);
  const cx=px/2,cy=px/2,R=px/2-3*dpr;
  const ang=(h*Math.PI/180)-Math.PI/2;
  const hx=cx+Math.cos(ang)*s*R;
  const hy=cy+Math.sin(ang)*s*R;
  const rad=Math.max(7*dpr,px*0.028);
  ctx.beginPath();ctx.arc(hx,hy,rad*1.9,0,Math.PI*2);
  ctx.fillStyle='rgba(0,0,0,.28)';ctx.fill();
  ctx.beginPath();ctx.arc(hx,hy,rad,0,Math.PI*2);
  ctx.fillStyle='rgb('+f.r+','+f.g+','+f.b+')';ctx.fill();
  ctx.lineWidth=2.2*dpr;ctx.strokeStyle='rgba(255,255,255,.96)';ctx.stroke();
}

function ensureWheel(){
  const cv=$('#ledWheel');
  if(!cv) return;
  const rect=cv.getBoundingClientRect();
  const size=Math.max(160,Math.round(rect.width||286));
  const dpr=Math.min(2,window.devicePixelRatio||1);
  const px=Math.round(size*dpr);
  if(wheel.canvas!==cv||wheel.px!==px){
    wheel.canvas=cv;wheel.px=px;wheel.dpr=dpr;
    cv.width=px;cv.height=px;
    wheel.base=document.createElement('canvas');
    wheel.base.width=px;wheel.base.height=px;
    paintWheel(wheel.base,px,dpr);
    wheel.ctx=cv.getContext('2d');
  }
  drawWheel();
}

function bindWheel(){
  const cv=$('#ledWheel');
  if(!cv) return;
  let dragging=false;
  const pick=(e)=>{
    const rect=cv.getBoundingClientRect();
    if(!rect.width) return;
    let dx=((e.clientX-rect.left)/rect.width)*2-1;
    let dy=((e.clientY-rect.top)/rect.height)*2-1;
    const dist=Math.hypot(dx,dy);
    if(dist>1){dx/=dist;dy/=dist;}
    const hue=((Math.atan2(dy,dx)*180/Math.PI)+90+360)%360;
    const sat=Math.min(1,dist);
    const [r,g,b]=hsvToRgb(hue,sat,1);
    applyLedColor(r,g,b);
  };
  cv.addEventListener('pointerdown',e=>{
    e.preventDefault();
    dragging=true;
    try{cv.setPointerCapture(e.pointerId)}catch(_){}
    pick(e);
    scheduleLedPush(true);
  });
  cv.addEventListener('pointermove',e=>{
    if(!dragging) return;
    pick(e);
    scheduleLedPush(false);
  });
  const end=e=>{
    if(!dragging) return;
    dragging=false;
    try{cv.releasePointerCapture(e.pointerId)}catch(_){}
    scheduleLedPush(true);
  };
  cv.addEventListener('pointerup',end);
  cv.addEventListener('pointercancel',end);
  cv.addEventListener('keydown',e=>{
    const f=state.leds[ledFocus()];
    const [h,s]=rgbToHsv(f.r,f.g,f.b);
    let nh=h,ns=s;
    const step=e.shiftKey?10:3;
    if(e.key==='ArrowLeft') nh=(h-step+360)%360;
    else if(e.key==='ArrowRight') nh=(h+step)%360;
    else if(e.key==='ArrowUp') ns=Math.min(1,s+step/100);
    else if(e.key==='ArrowDown') ns=Math.max(0,s-step/100);
    else return;
    e.preventDefault();
    const [r,g,b]=hsvToRgb(nh,ns,1);
    applyLedColor(r,g,b);
    scheduleLedPush(true);
  });
}

$$('#ledModes [data-led-mode]').forEach(b=>{
  b.onclick=()=>patchSelected({mode:b.dataset.ledMode},true);
});
$$('#ledPresets .led-dot').forEach(d=>{
  d.onclick=()=>{
    const [r,g,b]=d.dataset.rgb.split(',').map(Number);
    applyLedColor(r,g,b);
    scheduleLedPush(true);
  };
});
function bindLedRange(id,key){
  const el=$('#'+id);
  el.oninput=()=>{
    const patch={};
    patch[key]=+el.value;
    patchSelected(patch,false);
  };
  el.onchange=()=>scheduleLedPush(true);
}
bindLedRange('ledBrightness','brightness');
bindLedRange('ledSpeed','speed');
bindWheel();
$('#ledSelectAll').onclick=()=>{for(let i=0;i<LED_COUNT;i++)ledSel[i]=true;renderLeds()};
$('#ledClear').onclick=()=>{for(let i=0;i<LED_COUNT;i++)ledSel[i]=false;renderLeds()};
$('#ledInvert').onclick=()=>{for(let i=0;i<LED_COUNT;i++)ledSel[i]=!ledSel[i];renderLeds()};
window.addEventListener('resize',()=>{if(activeTab==='led') ensureWheel()});
/* ════════ 灯珠结束 ════════ */

let activeTab='motors';
let camStarted=false;
let camPowered=false;
let camBusy=false;
let camEpoch=0;

function renderCamStatus(powered, connected){
  camPowered=!!powered;
  $('#camStatus').textContent=!camPowered?'未供电（GPIO40 低）':(connected?'UVC 已连接 · MJPEG':'已供电 · 等待 UVC 设备…');
}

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
  img.onload=()=>{
    img.style.display='block';
    empty.style.display='none';
    if(camPowered) renderCamStatus(true,true);
  };
  img.onerror=()=>{img.style.display='none';empty.style.display='grid'};
  img.src='/stream?ts='+Date.now();
}

async function openCam(){
  if(camBusy) return;
  if(camPowered && camStarted) return;
  camBusy=true;
  camEpoch++;
  try{
    await api('/api/camera',{on:true});
    renderCamStatus(true,false);
    startCam();
    toast('GPIO40 已拉高，摄像头上电');
  }catch(e){toast('打开摄像头失败')}
  finally{camBusy=false}
}

async function closeCam(silent){
  if(camBusy) return;
  camBusy=true;
  camEpoch++;
  stopCam();
  try{
    await api('/api/camera',{on:false});
    renderCamStatus(false,false);
    if(!silent) toast('GPIO40 已拉低，摄像头断电');
  }catch(e){if(!silent) toast('关闭摄像头失败')}
  finally{camBusy=false}
}

async function leaveTab(tab){
  if(tab==='motors'){
    try{
      await api('/api/motor/stop_all',{});
      state.motors.forEach(m=>{m.mode='digital';m.dir='stop';m.speed=0});
    }catch(e){}
  }else if(tab==='camera'){
    await closeCam(true);
  }
}

async function enterTab(tab){
  $$('.tab').forEach(t=>t.classList.toggle('active', t.dataset.tab===tab));
  $$('.panel').forEach(p=>p.classList.toggle('active', p.id==='panel-'+tab));
  activeTab=tab;
  if(tab==='motors') renderMotors();
  if(tab==='servos') renderServos();
  if(tab==='led') renderLeds();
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
$('#camOpen').onclick=openCam;
$('#camClose').onclick=closeCam;

const audioStateText={idle:'空闲',recording:'录音中…',playing:'正在播放录音',playing_wav:'正在播放测试音'};
function applyAudioState(name){
  const key=name||'idle';
  $('#audioState').textContent=audioStateText[key]||key;
  $('#audioPlayMp3').disabled=key!=='idle';
}
$('#audioPlayMp3').onclick=async()=>{
  try{
    await api('/api/audio/play',{});
    applyAudioState('playing_wav');
    toast('正在播放测试音');
  }catch(e){toast('播放失败，可能正在录音或播放')}
};

async function poll(){
  const epoch=camEpoch;
  try{
    const s=await api('/api/status');
    $('#aliveDot').classList.add('on');
    $('#aliveText').textContent=(s.ssid?s.ssid+' · ':'')+'192.168.4.1';
    if(activeTab==='camera' && !camBusy && epoch===camEpoch){
      const live=camStarted && $('#camImg').style.display==='block';
      const powered=!!s.camera_powered || live;
      renderCamStatus(powered, !!s.camera_connected || live);
      if(powered){
        if(!camStarted) startCam();
      }else if(camStarted){
        stopCam();
      }
    }
    if(activeTab==='motors' && Array.isArray(s.motors)){
      s.motors.forEach((m,i)=>{if(state.motors[i]){state.motors[i].mode=m.mode||'digital';state.motors[i].dir=m.dir;state.motors[i].speed=m.speed}});
    }
    if(activeTab==='servos' && Array.isArray(s.servos)){
      s.servos.forEach((a,i)=>{if(i<state.servos.length) state.servos[i]=a});
    }
    if(activeTab==='led' && Array.isArray(s.leds) && !ledBusy && !ledPushTimer && Date.now()>ledDirtyUntil){
      s.leds.forEach((l,i)=>{if(state.leds[i])Object.assign(state.leds[i],l)});
      renderLeds();
    }
    if(s.audio) applyAudioState(s.audio);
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
