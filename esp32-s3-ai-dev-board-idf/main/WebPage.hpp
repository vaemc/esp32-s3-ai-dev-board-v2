#pragma once

// Embedded control page — visual style adapted from wheat-pulse-c3-279
static const char kWebPageIndex[] = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, viewport-fit=cover">
  <meta name="theme-color" content="#111111">
  <title>四电机控制</title>
  <style>
    :root {
      --bg: #111111;
      --surface: #1a1a1a;
      --surface-hover: #222222;
      --border: rgba(255, 255, 255, 0.08);
      --border-active: rgba(255, 255, 255, 0.22);
      --text: #f5f5f5;
      --muted: rgba(245, 245, 245, 0.45);
      --accent: #ffffff;
      --ok: #34d399;
      --err: #f87171;
      --radius: 16px;
    }

    * { box-sizing: border-box; margin: 0; padding: 0; }

    body {
      min-height: 100vh;
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      background: var(--bg);
      color: var(--text);
      -webkit-font-smoothing: antialiased;
      padding: max(20px, env(safe-area-inset-top)) 16px max(24px, env(safe-area-inset-bottom));
    }

    .wrap {
      max-width: 420px;
      margin: 0 auto;
      display: grid;
      gap: 28px;
    }

    .top {
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding-top: 4px;
    }

    .brand {
      font-size: 0.8125rem;
      font-weight: 600;
      letter-spacing: 0.12em;
      text-transform: uppercase;
      color: var(--muted);
    }

    .online {
      display: inline-flex;
      align-items: center;
      gap: 6px;
      font-size: 0.75rem;
      color: var(--muted);
    }

    .online i {
      width: 6px;
      height: 6px;
      border-radius: 50%;
      background: var(--ok);
      box-shadow: 0 0 8px rgba(52, 211, 153, 0.6);
    }

    .online.off i {
      background: var(--err);
      box-shadow: 0 0 8px rgba(248, 113, 113, 0.5);
    }

    .section-head {
      display: flex;
      align-items: baseline;
      justify-content: space-between;
      margin-bottom: 12px;
    }

    .section-head h2 {
      font-size: 0.9375rem;
      font-weight: 600;
    }

    .section-head span {
      font-size: 0.75rem;
      color: var(--muted);
    }

    .row {
      display: grid;
      grid-template-columns: 1fr 1fr 1fr;
      gap: 10px;
    }

    .btn {
      border: 1px solid var(--border);
      border-radius: var(--radius);
      background: var(--surface);
      color: var(--text);
      font-size: 0.875rem;
      font-weight: 500;
      padding: 15px 10px;
      cursor: pointer;
      transition: background 0.15s ease, border-color 0.15s ease, transform 0.12s ease;
    }

    .btn:hover:not(:disabled) {
      background: var(--surface-hover);
      border-color: var(--border-active);
    }

    .btn:active:not(:disabled) {
      transform: scale(0.985);
    }

    .btn:disabled {
      opacity: 0.5;
      cursor: wait;
    }

    .btn-primary {
      background: var(--accent);
      color: #111;
      border-color: transparent;
      font-weight: 600;
    }

    .btn-primary:hover:not(:disabled) {
      background: #e8e8e8;
      border-color: transparent;
    }

    .btn-stop {
      grid-column: 1 / -1;
    }

    .motor-card {
      border: 1px solid var(--border);
      border-radius: var(--radius);
      background: var(--surface);
      padding: 14px;
    }

    .motors {
      display: grid;
      gap: 10px;
    }

    .motor-title {
      font-size: 0.9375rem;
      font-weight: 600;
      margin-bottom: 10px;
    }

    .motor-state {
      margin-top: 10px;
      text-align: center;
      font-size: 0.8125rem;
      color: var(--muted);
      min-height: 18px;
    }

    .hint {
      min-height: 18px;
      margin-top: 10px;
      text-align: center;
      font-size: 0.8125rem;
      color: var(--muted);
    }

    .hint.ok { color: var(--ok); }
    .hint.err { color: var(--err); }
  </style>
</head>
<body>
  <div class="wrap">
    <div class="top">
      <div class="brand">ESP32-S3 Motor</div>
      <div class="online" id="netStatus"><i></i><span id="netText">连接中…</span></div>
    </div>

    <section>
      <div class="section-head">
        <h2>全部电机</h2>
        <span>联动控制</span>
      </div>
      <div class="row">
        <button class="btn btn-primary" type="button" data-cmd="all-fwd">全部正转</button>
        <button class="btn btn-primary" type="button" data-cmd="all-rev">全部反转</button>
        <button class="btn" type="button" data-cmd="all-stop">全部停止</button>
      </div>
      <div class="hint" id="globalHint"></div>
    </section>

    <section>
      <div class="section-head">
        <h2>独立控制</h2>
        <span>电机 1–4</span>
      </div>
      <div class="motors" id="motors"></div>
    </section>
  </div>

  <script>
    var motorsEl = document.getElementById('motors');
    var globalHint = document.getElementById('globalHint');
    var netStatus = document.getElementById('netStatus');
    var netText = document.getElementById('netText');
    var labels = { stop: '停止', forward: '正转', reverse: '反转' };

    function setHint(el, text, type) {
      el.textContent = text || '';
      el.className = 'hint' + (type ? ' ' + type : '');
    }

    function sendCmd(body) {
      return fetch('/motor', { method: 'POST', body: body })
        .then(function(r) {
          if (!r.ok) throw new Error();
          return r.text();
        });
    }

    function refreshStatus() {
      return fetch('/status')
        .then(function(r) {
          if (!r.ok) throw new Error();
          return r.json();
        })
        .then(function(data) {
          netStatus.classList.remove('off');
          netText.textContent = data.ip ? ('IP ' + data.ip) : '已连接';
          for (var i = 1; i <= 4; i++) {
            var st = document.getElementById('state-' + i);
            if (st && data.motors) {
              st.textContent = labels[data.motors[i - 1]] || data.motors[i - 1];
            }
          }
        })
        .catch(function() {
          netStatus.classList.add('off');
          netText.textContent = '离线';
        });
    }

    function onAllCmd(cmd) {
      setHint(globalHint, '执行中…');
      sendCmd(cmd)
        .then(function() {
          setHint(globalHint, '已发送', 'ok');
          return refreshStatus();
        })
        .catch(function() {
          setHint(globalHint, '失败', 'err');
        });
    }

    for (var m = 1; m <= 4; m++) {
      var card = document.createElement('div');
      card.className = 'motor-card';
      card.innerHTML =
        '<div class="motor-title">电机 ' + m + '</div>' +
        '<div class="row">' +
        '<button class="btn" type="button" data-cmd="' + m + '-fwd">正转</button>' +
        '<button class="btn" type="button" data-cmd="' + m + '-rev">反转</button>' +
        '<button class="btn btn-stop" type="button" data-cmd="' + m + '-stop">停止</button>' +
        '</div>' +
        '<div class="motor-state" id="state-' + m + '">—</div>';
      motorsEl.appendChild(card);
    }

    document.body.addEventListener('click', function(e) {
      var btn = e.target.closest('[data-cmd]');
      if (!btn || btn.disabled) return;
      var cmd = btn.dataset.cmd;
      if (cmd.indexOf('all-') === 0) {
        onAllCmd(cmd);
        return;
      }
      var hint = btn.closest('.motor-card').querySelector('.motor-state');
      btn.disabled = true;
      sendCmd(cmd)
        .then(function() { return refreshStatus(); })
        .catch(function() {
          if (hint) hint.textContent = '失败';
        })
        .finally(function() { btn.disabled = false; });
    });

    refreshStatus();
    setInterval(refreshStatus, 3000);
  </script>
</body>
</html>)HTML";
