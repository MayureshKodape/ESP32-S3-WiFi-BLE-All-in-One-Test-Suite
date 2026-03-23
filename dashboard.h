#pragma once
// dashboard.h — Web dashboard HTML for ESP32-S3 Test Suite v13
//
// WHY THIS IS A SEPARATE FILE:
// The Arduino IDE preprocessor scans every .ino file looking for C++ function
// prototypes to auto-generate. It uses a naive regex scanner that misreads
// JavaScript code inside raw string literals as C++, producing:
//   error: 'asyncfunction' does not name a type
// .h files are included by the compiler directly and bypass this scan.
// Result: JS inside R"HTML()" works perfectly when the string lives here.

const char DASHBOARD[] = R"HTML(
<!DOCTYPE html><html lang="en"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32-S3 Test Suite</title>
<style>
:root{--bg:#0d1117;--card:#161b22;--border:#30363d;--accent:#58a6ff;
  --green:#3fb950;--red:#f85149;--yellow:#d29922;--orange:#e3b341;
  --blue:#58a6ff;--gray:#8b949e;--text:#c9d1d9;--sub:#8b949e;}
*{box-sizing:border-box;margin:0;padding:0;}
body{background:var(--bg);color:var(--text);font-family:'Segoe UI',system-ui,sans-serif;font-size:13px;}
header{background:linear-gradient(90deg,#0d1117,#1a2332);padding:14px 20px;
  display:flex;align-items:center;gap:10px;border-bottom:1px solid var(--border);flex-wrap:wrap;}
header h1{font-size:17px;font-weight:700;color:#fff;margin-right:auto;}
.chip{background:#21262d;border:1px solid var(--border);color:var(--sub);
  border-radius:6px;padding:3px 9px;font-size:11px;font-family:monospace;}
.chip.on{color:var(--green);border-color:#238636;}
.chip.off{color:var(--red);border-color:#8b2020;}
.chip.warn{color:var(--yellow);border-color:#9e6a03;}
.tabs{display:flex;gap:4px;padding:10px 20px;border-bottom:1px solid var(--border);background:#0d1117;flex-wrap:wrap;}
.tab{padding:7px 14px;border-radius:6px;cursor:pointer;font-size:12px;font-weight:600;color:var(--sub);border:1px solid transparent;}
.tab:hover{color:var(--text);background:#21262d;}
.tab.active{color:var(--accent);background:#0d419d20;border-color:#1f6feb;}
.pane{display:none;padding:16px 20px;} .pane.active{display:block;}
.grid2{display:grid;grid-template-columns:1fr 1fr;gap:14px;}
.grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:14px;}
@media(max-width:800px){.grid2,.grid3{grid-template-columns:1fr;}}
.card{background:var(--card);border:1px solid var(--border);border-radius:10px;padding:14px;}
.card h2{font-size:11px;font-weight:700;color:var(--sub);text-transform:uppercase;letter-spacing:.06em;margin-bottom:12px;}
.row{display:flex;align-items:center;gap:8px;padding:5px 0;border-bottom:1px solid var(--border);}
.row:last-child{border-bottom:none;}
.row .lbl{flex:1;font-size:12px;} .row .val{font-family:monospace;font-size:11px;color:var(--sub);}
.badge{display:inline-block;padding:2px 8px;border-radius:10px;font-size:10px;font-weight:700;}
.badge.PASS{background:#0f2a17;color:var(--green);}
.badge.FAIL{background:#2a0f0f;color:var(--red);}
.badge.WARN{background:#2a1f0f;color:var(--orange);}
.badge.RUNNING{background:#0f1f2a;color:var(--blue);animation:pulse 1s infinite;}
.badge.INFO{background:#1c2128;color:var(--sub);}
.badge.PENDING{background:#1c2128;color:#484f58;}
@keyframes pulse{0%,100%{opacity:1}50%{opacity:.4}}
.btn{background:#21262d;color:var(--text);border:1px solid var(--border);border-radius:6px;padding:6px 12px;cursor:pointer;font-size:11px;font-weight:600;transition:all .15s;white-space:nowrap;}
.btn:hover{background:#30363d;}
.btn.blue{background:#0d419d;color:#fff;border-color:#1f6feb;}
.btn.blue:hover{background:#1158c7;}
.btn.green{background:#0f2a17;color:var(--green);border-color:#238636;}
.btn.red{background:#2a0f0f;color:var(--red);border-color:#8b2020;}
.btn-row{display:flex;flex-wrap:wrap;gap:6px;margin-top:8px;}
.bar-wrap{background:#0d1117;border-radius:4px;height:12px;overflow:hidden;margin:4px 0;}
.bar{height:100%;border-radius:4px;transition:width .6s,background .6s;}
input[type=text],input[type=password],input[type=number]{background:#0d1117;border:1px solid var(--border);color:var(--text);border-radius:6px;padding:6px 10px;width:100%;font-size:12px;margin-top:3px;}
input:focus{outline:none;border-color:var(--accent);}
.banner{border-radius:8px;padding:10px 14px;margin-bottom:12px;font-size:12px;display:none;}
.banner.warn{background:#2a1f0f;border:1px solid #9e6a03;color:var(--orange);}
.log{background:#0d1117;border:1px solid var(--border);border-radius:8px;padding:10px;height:240px;overflow-y:auto;font-family:monospace;font-size:11px;color:#7dd3fc;line-height:1.55;}
table{width:100%;border-collapse:collapse;}
th{text-align:left;color:var(--sub);font-size:10px;font-weight:700;padding:6px 8px;text-transform:uppercase;border-bottom:1px solid var(--border);}
td{padding:6px 8px;border-bottom:1px solid #21262d;font-size:11px;vertical-align:top;}
td.mono{font-family:monospace;color:var(--sub);word-break:break-all;font-size:10px;}
td.ts{color:#484f58;font-family:monospace;font-size:10px;}
</style>
</head><body>
<header>
  <span>📡</span>
  <h1>ESP32-S3 Test Suite v13</h1>
  <span class="chip" id="hdr_wifi">WiFi: -</span>
  <span class="chip" id="hdr_ble">BLE: -</span>
  <span class="chip" id="hdr_heap">Heap: -</span>
  <span class="chip" id="hdr_up">Up: 0s</span>
</header>
<div class="tabs">
  <div class="tab active" onclick="tab('ov',this)">📊 Overview</div>
  <div class="tab" onclick="tab('wifi',this)">📶 WiFi</div>
  <div class="tab" onclick="tab('ble',this)">🔵 BLE</div>
  <div class="tab" onclick="tab('stress',this)">🔥 Stress</div>
  <div class="tab" onclick="tab('res',this)">📋 Results</div>
  <div class="tab" onclick="tab('cfg',this)">⚙️ Config</div>
  <div class="tab" onclick="tab('log',this)">📜 Logs</div>
</div>

<!-- OVERVIEW -->
<div class="pane active" id="pane-ov">
  <div id="bw" class="banner warn">⚠️ WiFi OUT OF RANGE — Last good: <span id="bw_d">-</span></div>
  <div id="bb" class="banner warn">⚠️ BLE OUT OF RANGE — Last seen: <span id="bb_d">-</span></div>
  <div class="grid3">
    <div class="card">
      <h2>📶 WiFi</h2>
      <div class="row"><div class="lbl">STA</div><div class="val" id="ov_sta">-</div></div>
      <div class="row"><div class="lbl">AP IP</div><div class="val" id="ov_apip">-</div></div>
      <div class="row"><div class="lbl">AP Clients</div><div class="val" id="ov_apcl">0</div></div>
      <div class="row"><div class="lbl">RSSI</div><div class="val" id="ov_rssi">-</div></div>
      <div class="bar-wrap"><div class="bar" id="bwifi"></div></div>
      <div style="font-size:10px;color:var(--sub)" id="ov_rssi_q">-</div>
    </div>
    <div class="card">
      <h2>🔵 BLE</h2>
      <div class="row"><div class="lbl">Client</div><div class="val" id="ov_bci">-</div></div>
      <div class="row"><div class="lbl">Advertising</div><div class="val" id="ov_badv">-</div></div>
      <div class="row"><div class="lbl">Name</div><div class="val">ESP32-S3-Test</div></div>
      <div style="font-size:10px;color:var(--sub);margin-top:6px" id="ov_bts">-</div>
    </div>
    <div class="card">
      <h2>🖥️ System</h2>
      <div class="row"><div class="lbl">Chip</div><div class="val">ESP32-S3</div></div>
      <div class="row"><div class="lbl">Uptime</div><div class="val" id="ov_up">-</div></div>
      <div class="row"><div class="lbl">Free Heap</div><div class="val" id="ov_heap">-</div></div>
      <div class="row"><div class="lbl">Min Heap</div><div class="val" id="ov_mheap">-</div></div>
      <div class="row"><div class="lbl">Chip Temp</div><div class="val" id="ov_temp">-</div></div>
    </div>
  </div>
  <div class="grid2" style="margin-top:14px">
    <div class="card">
      <h2>📶 WiFi Tests</h2>
      <div class="btn-row">
        <button class="btn blue" onclick="p('/test/wifi/sta')">STA Connect</button>
        <button class="btn" onclick="p('/test/wifi/ap')">AP Info</button>
        <button class="btn" onclick="p('/test/wifi/apsta')">AP+STA</button>
        <button class="btn" onclick="p('/test/wifi/http')">HTTP</button>
        <button class="btn" onclick="p('/test/wifi/tcp')">TCP</button>
        <button class="btn" onclick="p('/test/wifi/udp')">UDP</button>
        <button class="btn" onclick="p('/test/wifi/mqtt')">MQTT</button>
        <button class="btn" onclick="p('/test/wifi/file')">File</button>
        <button class="btn" onclick="p('/test/wifi/range')">Range/RSSI</button>
        <button class="btn" onclick="p('/test/wifi/reconnect')">Reconnect</button>
        <button class="btn" onclick="p('/test/wifi/ping')">Ping/IP</button>
        <button class="btn" onclick="p('/test/wifi/multidevice')">Multi-Device</button>
        <button class="btn" onclick="p('/test/wifi/ota')">OTA Info</button>
        <button class="btn" onclick="p('/test/power')">Power/Health</button>
      </div>
    </div>
    <div class="card">
      <h2>🔵 BLE Tests</h2>
      <div class="btn-row">
        <button class="btn blue" onclick="p('/test/ble/adv')">Advertising</button>
        <button class="btn" onclick="p('/test/ble/msg')">Short MSG</button>
        <button class="btn" onclick="p('/test/ble/longmsg')">Long MSG</button>
        <button class="btn" onclick="p('/test/ble/edge')">Edge Cases</button>
        <button class="btn" onclick="p('/test/ble/file')">File TX</button>
        <button class="btn" onclick="p('/test/ble/range')">Range</button>
        <button class="btn" onclick="p('/test/ble/reconnect')">Reconnect</button>
        <button class="btn" onclick="p('/test/ble/security')">Security</button>
        <button class="btn" onclick="p('/test/ble/perf')">Performance</button>
        <button class="btn green" onclick="p('/test/combined')">Combined WiFi+BLE</button>
      </div>
      <div style="display:flex;gap:6px;margin-top:10px">
        <input type="text" id="bmsg" placeholder="Custom BLE message...">
        <button class="btn blue" onclick="sbm()">Send</button>
      </div>
    </div>
  </div>
</div>

<!-- WIFI -->
<div class="pane" id="pane-wifi">
  <div class="grid2">
    <div class="card">
      <h2>Connectivity — set SSID in ⚙️ Config first</h2>
      <div class="btn-row">
        <button class="btn blue" onclick="p('/test/wifi/sta')">✅ STA Connect</button>
        <button class="btn" onclick="p('/test/wifi/ap')">✅ AP Mode</button>
        <button class="btn" onclick="p('/test/wifi/apsta')">✅ AP+STA</button>
        <button class="btn" onclick="p('/test/wifi/reconnect')">🔄 Reconnect</button>
        <button class="btn" onclick="p('/test/wifi/multidevice')">📱 Multi-Device</button>
        <button class="btn" onclick="p('/test/wifi/ping')">🔍 Ping/IP/GW</button>
      </div>
    </div>
    <div class="card">
      <h2>Protocol Tests</h2>
      <div class="btn-row">
        <button class="btn" onclick="p('/test/wifi/http')">🌐 HTTP GET</button>
        <button class="btn" onclick="p('/test/wifi/tcp')">⚡ TCP</button>
        <button class="btn" onclick="p('/test/wifi/udp')">📦 UDP/NTP</button>
        <button class="btn" onclick="p('/test/wifi/mqtt')">📨 MQTT</button>
      </div>
    </div>
    <div class="card">
      <h2>File Manager — LittleFS on ESP32</h2>
      <div class="btn-row">
        <button class="btn green" onclick="p('/test/wifi/file')">📝 Create test file</button>
        <button class="btn" onclick="loadFiles()">🔄 Refresh file list</button>
        <button class="btn" onclick="fetchFsInfo()">💾 Storage info</button>
      </div>
      <div id="fs_info" style="margin:8px 0;font-size:11px;color:var(--sub);font-family:monospace"></div>
      <div id="file_list" style="margin:8px 0;font-size:11px;color:var(--sub)">Click Refresh to see files</div>
      <div style="margin-top:10px;border-top:1px solid var(--border);padding-top:10px">
        <div style="font-size:11px;color:var(--sub);margin-bottom:6px">Upload file from PC/phone to ESP32 LittleFS:</div>
        <label id="upl_label" style="display:block;background:#0d1117;border:2px dashed var(--border);
          border-radius:8px;padding:14px;text-align:center;cursor:pointer;font-size:11px;color:var(--sub)"
          ondragover="event.preventDefault()" ondrop="dropFile(event)">
          📁 Click to choose file, or drag &amp; drop here
          <span id="upl_fname" style="color:var(--accent);display:block;margin-top:4px"></span>
          <input type="file" id="upl_f" style="display:none" onchange="fileChosen(this)">
        </label>
        <div class="bar-wrap" id="upl_pw" style="display:none;margin-top:6px">
          <div class="bar" id="upl_pb"></div>
        </div>
        <div class="btn-row" style="margin-top:6px">
          <button class="btn blue" onclick="document.getElementById('upl_label').click()">📂 Choose File</button>
          <button class="btn green" id="upl_go" onclick="doUpload()" disabled>⬆ Upload to ESP32</button>
        </div>
        <div id="upl_st" style="margin-top:4px;font-size:11px;color:var(--sub)">No file selected</div>
      </div>
    </div>
    <div class="card">
      <h2>Range / RSSI</h2>
      <div id="wd_rssi" style="font-size:24px;font-weight:700;margin-bottom:4px">- dBm</div>
      <div id="wd_q" style="font-size:11px;color:var(--sub);margin-bottom:6px">-</div>
      <div class="bar-wrap"><div class="bar" id="bwifi2"></div></div>
      <div id="wlk" style="display:none;margin-top:8px;font-size:11px;color:var(--orange)">
        📍 Last good: <b id="wlk_r">-</b> dBm at <b id="wlk_t">-</b>s
      </div>
      <div class="btn-row" style="margin-top:10px">
        <button class="btn" onclick="p('/test/wifi/range')">📡 Read RSSI Now</button>
      </div>
      <div style="margin-top:8px;font-size:11px;color:var(--sub);line-height:1.8">
        🟢 ≥-50 Excellent &nbsp;🟡 -65 Good &nbsp;🟠 -75 Fair &nbsp;🔴 -85 Poor &nbsp;❌ &lt;-95 OOR
      </div>
    </div>
    <div class="card">
      <h2>⬇ Download file from URL → ESP32</h2>
      <div style="font-size:11px;color:var(--sub);margin-bottom:8px;line-height:1.8">
        ESP32 fetches URL and saves to LittleFS.<br>
        PC server: <code>python -m http.server 8080</code><br>
        Use: <code>http://YOUR-PC-IP:8080/filename.txt</code>
      </div>
      <label style="font-size:11px;color:var(--sub)">File URL
        <input type="text" id="dl_url" placeholder="http://192.168.1.100:8080/myfile.txt">
      </label>
      <label style="font-size:11px;color:var(--sub);margin-top:6px;display:block">Save as
        <input type="text" id="dl_name" placeholder="myfile.txt">
      </label>
      <div class="btn-row" style="margin-top:8px">
        <button class="btn blue" onclick="doURLDownload()">⬇ Fetch to ESP32</button>
      </div>
      <div id="dl_st" style="margin-top:6px;font-size:11px;color:var(--sub)"></div>
    </div>
    <div class="card">
      <h2>⚡ OTA Firmware Update</h2>
      <label style="font-size:11px;color:var(--sub)">Firmware .bin URL
        <input type="text" id="ota_url" placeholder="http://192.168.1.100:8080/firmware.bin">
      </label>
      <div class="btn-row" style="margin-top:6px">
        <button class="btn red" onclick="doURLOTA()">⚡ OTA from URL</button>
      </div>
      <div id="ota_url_st" style="margin-top:4px;font-size:11px;color:var(--sub)"></div>
      <div style="margin-top:10px;padding-top:8px;border-top:1px solid var(--border)">
        <div style="font-size:11px;color:var(--sub);margin-bottom:6px">Or flash .bin file directly:</div>
        <input type="file" id="ota_f" accept=".bin" style="color:var(--text);width:100%">
        <div class="btn-row" style="margin-top:6px">
          <button class="btn" onclick="doOTA()">⚡ Flash .bin file</button>
          <button class="btn" onclick="p('/test/power')">🔋 Health</button>
        </div>
        <div id="ota_st" style="margin-top:4px;font-size:11px;color:var(--sub)"></div>
      </div>
    </div>
  </div>
</div>

<!-- BLE -->
<div class="pane" id="pane-ble">
  <div style="background:#0d1f2d;border:1px solid #1f6feb;border-radius:8px;padding:12px;margin-bottom:14px;font-size:12px;line-height:1.8">
    🔵 Install <b>nRF Connect</b> → Scanner → <b>ESP32-S3-Test</b> → Connect<br>
    Service: <code>4fafc201-1fb5-459e-8fcc-c5c9c331914b</code><br>
    TX(notify): <code>beb5483e-36e1-4688-b7f5-ea07361b26a8</code> &nbsp;|&nbsp;
    RX(write): <code>6e400002-b5a3-f393-e0a9-e50e24dcca9e</code>
  </div>
  <div class="grid2">
    <div class="card">
      <h2>Basic + Messaging</h2>
      <div class="btn-row">
        <button class="btn blue" onclick="p('/test/ble/adv')">Advertising</button>
        <button class="btn" onclick="p('/test/ble/msg')">Short MSG</button>
        <button class="btn" onclick="p('/test/ble/longmsg')">Long MSG</button>
        <button class="btn" onclick="p('/test/ble/edge')">Edge Cases</button>
        <button class="btn" onclick="p('/test/ble/reconnect')">Reconnect</button>
      </div>
      <div style="display:flex;gap:6px;margin-top:10px">
        <input type="text" id="bmsg2" placeholder="Custom message...">
        <button class="btn blue" onclick="sbm2()">Send</button>
      </div>
    </div>
    <div class="card">
      <h2>File / Range / Perf / Security</h2>
      <div class="btn-row">
        <button class="btn" onclick="p('/test/ble/file')">📁 File Transfer</button>
        <button class="btn" onclick="p('/test/ble/range')">📡 Range</button>
        <button class="btn" onclick="p('/test/ble/perf')">⚡ Performance</button>
        <button class="btn" onclick="p('/test/ble/security')">🔒 Security</button>
      </div>
      <div id="ble_range_d" style="margin-top:10px;font-size:11px;color:var(--sub)">-</div>
      <div style="margin-top:10px">
        <button class="btn" onclick="window.open('/download/ble','_blank')">⬇ Download BLE received file</button>
      </div>
    </div>
  </div>
</div>

<!-- STRESS -->
<div class="pane" id="pane-stress">
  <div class="grid2">
    <div class="card">
      <h2>🔥 WiFi Stress (24-72h)</h2>
      <div id="ws_st" style="font-family:monospace;font-size:11px;margin-bottom:10px">Not running</div>
      <div class="btn-row">
        <button class="btn green" onclick="p('/test/wifi/stress/start')">▶ Start</button>
        <button class="btn red" onclick="p('/test/wifi/stress/stop')">⏹ Stop</button>
      </div>
    </div>
    <div class="card">
      <h2>🔵 BLE Stress (24-48h)</h2>
      <div id="bs_st" style="font-family:monospace;font-size:11px;margin-bottom:10px">Not running</div>
      <div class="btn-row">
        <button class="btn green" onclick="p('/test/ble/stress/start')">▶ Start</button>
        <button class="btn red" onclick="p('/test/ble/stress/stop')">⏹ Stop</button>
      </div>
    </div>
    <div class="card">
      <h2>🔗 Combined WiFi+BLE</h2>
      <div class="btn-row">
        <button class="btn blue" onclick="p('/test/combined')">▶ Run Combined Test</button>
        <button class="btn" onclick="p('/test/power')">🔋 Power/Health</button>
      </div>
    </div>
  </div>
</div>

<!-- RESULTS -->
<div class="pane" id="pane-res">
  <div class="card">
    <h2>All Test Results</h2>
    <div style="overflow-x:auto">
      <table><thead><tr>
        <th>Test</th><th>Status</th><th>Detail</th><th>Time</th>
      </tr></thead><tbody id="rtbl"></tbody></table>
    </div>
    <div class="btn-row" style="margin-top:10px">
      <button class="btn red" onclick="p('/clearresults')">🗑 Clear All</button>
    </div>
  </div>
</div>

<!-- CONFIG -->
<div class="pane" id="pane-cfg">
  <div class="grid2">
    <div class="card">
      <h2>📡 WiFi Mode Control</h2>
      <div style="font-size:11px;color:var(--sub);margin-bottom:10px;line-height:1.7">
        Current mode: <strong id="cur_mode" style="color:var(--accent)">—</strong><br>
        ⚠️ STA-Only turns off the AP hotspot. Set SSID first.
      </div>
      <div class="btn-row">
        <button class="btn" id="btn_ap" onclick="setMode(0)">📡 AP Only</button>
        <button class="btn" id="btn_sta" onclick="setMode(1)">📶 STA Only</button>
        <button class="btn blue" id="btn_apsta" onclick="setMode(2)">🔗 AP + STA</button>
      </div>
      <div id="mode_st" style="margin-top:8px;font-size:11px;color:var(--sub)"></div>
    </div>
    <div class="card">
      <h2>⚙️ WiFi STA Credentials</h2>
      <div style="font-size:11px;color:var(--sub);margin-bottom:8px">Current SSID: <strong id="cur_ssid">-</strong></div>
      <label style="font-size:11px;color:var(--sub)">Router SSID
        <input type="text" id="cfg_s" placeholder="YourRouterSSID">
      </label>
      <label style="font-size:11px;color:var(--sub);margin-top:8px;display:block">Password
        <input type="password" id="cfg_p" placeholder="YourRouterPassword">
      </label>
      <div class="btn-row">
        <button class="btn green" onclick="saveWifi()">💾 Save + Connect Now</button>
      </div>
      <div id="cfg_wifi_st" style="margin-top:8px;font-size:12px;min-height:20px;color:var(--green)"></div>
    </div>
    <div class="card">
      <h2>⚙️ MQTT Broker</h2>
      <label style="font-size:11px;color:var(--sub)">Broker Host
        <input type="text" id="cfg_mh" placeholder="broker.hivemq.com">
      </label>
      <label style="font-size:11px;color:var(--sub);margin-top:8px;display:block">Port
        <input type="number" id="cfg_mp" placeholder="1883">
      </label>
      <div class="btn-row"><button class="btn green" onclick="saveMQTT()">💾 Save MQTT</button></div>
      <div id="cfg_mqtt_st" style="margin-top:8px;font-size:12px;color:var(--green)"></div>
    </div>
  </div>
</div>

<!-- LOGS -->
<div class="pane" id="pane-log">
  <div class="card">
    <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:8px">
      <span style="font-size:11px;font-weight:700;color:var(--sub);text-transform:uppercase">Live Log</span>
      <button class="btn" onclick="document.getElementById('logbox').textContent=''">Clear</button>
    </div>
    <div class="log" id="logbox">Loading...</div>
  </div>
</div>

<script>
function tab(id,el){document.querySelectorAll('.tab').forEach(t=>t.classList.remove('active'));document.querySelectorAll('.pane').forEach(t=>t.classList.remove('active'));el.classList.add('active');document.getElementById('pane-'+id).classList.add('active');}
async function p(url){try{await fetch(url,{method:'POST'});}catch(e){}}
function sbm(){const m=document.getElementById('bmsg').value.trim();if(m)fetch('/test/ble/sendmsg',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'msg='+encodeURIComponent(m)});}
function sbm2(){const m=document.getElementById('bmsg2').value.trim();if(m)fetch('/test/ble/sendmsg',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'msg='+encodeURIComponent(m)});}

async function setMode(m){
  const names=['AP-Only','STA-Only','AP+STA'],urls=['/wifi/mode/ap','/wifi/mode/sta','/wifi/mode/apsta'];
  document.getElementById('mode_st').textContent='Switching to '+names[m]+'...';
  try{const r=await fetch(urls[m],{method:'POST'});document.getElementById('mode_st').textContent=await r.text();}
  catch(e){document.getElementById('mode_st').textContent='Error:'+e;}
}
async function saveWifi(){
  const s=document.getElementById('cfg_s').value.trim(),pw=document.getElementById('cfg_p').value;
  if(!s){document.getElementById('cfg_wifi_st').style.color='var(--red)';document.getElementById('cfg_wifi_st').textContent='ERROR: SSID cannot be empty!';return;}
  document.getElementById('cfg_wifi_st').style.color='var(--sub)';document.getElementById('cfg_wifi_st').textContent='Saving...';
  try{const r=await fetch('/config/wifi',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(pw)});
    document.getElementById('cfg_wifi_st').style.color='var(--green)';document.getElementById('cfg_wifi_st').textContent=await r.text();}
  catch(e){document.getElementById('cfg_wifi_st').textContent='Error: '+e;}
}
async function saveMQTT(){
  const h=document.getElementById('cfg_mh').value.trim(),pt=document.getElementById('cfg_mp').value;
  const r=await fetch('/config/mqtt',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'host='+encodeURIComponent(h)+'&port='+encodeURIComponent(pt)});
  document.getElementById('cfg_mqtt_st').textContent=await r.text();
}
async function fetchFsInfo(){try{const r=await fetch('/fsinfo');document.getElementById('fs_info').textContent=await r.text();}catch(e){document.getElementById('fs_info').textContent='Error: '+e;}}
async function loadFiles(){
  fetchFsInfo();
  try{
    const files=await(await fetch('/files')).json();
    const el=document.getElementById('file_list');
    if(!files.length){el.textContent='No files on ESP32 yet.';return;}
    let html='<table style="width:100%;font-size:11px"><tr><th style="text-align:left;color:var(--sub);padding:4px 6px">Name</th><th style="color:var(--sub);padding:4px 6px">Size</th><th style="color:var(--sub);padding:4px 6px">Actions</th></tr>';
    files.forEach(f=>{const nm=f.name.replace(/^\//,'');
      html+='<tr><td style="padding:4px 6px;font-family:monospace">'+nm+'</td>'
           +'<td style="padding:4px 6px;color:var(--sub)">'+f.size+'B</td>'
           +'<td style="padding:4px 6px"><a href="/download/any?name='+encodeURIComponent(nm)+'" style="color:var(--accent);margin-right:10px">⬇ Download</a>'
           +'<span style="color:var(--red);cursor:pointer" onclick="delFile(\''+nm+'\')">🗑 Delete</span></td></tr>';});
    el.innerHTML=html+'</table>';
  }catch(e){document.getElementById('file_list').textContent='Error: '+e;}
}
async function delFile(name){if(!confirm('Delete '+name+' from ESP32?')) return;await fetch('/delete?name='+encodeURIComponent(name),{method:'POST'});loadFiles();}
async function doURLDownload(){
  const url=document.getElementById('dl_url').value.trim(),name=document.getElementById('dl_name').value.trim()||'downloaded.txt';
  if(!url){alert('Enter a URL first');return;}
  document.getElementById('dl_st').textContent='Sending to ESP32...';
  try{await fetch('/download/url',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'url='+encodeURIComponent(url)+'&name='+encodeURIComponent(name)});
    document.getElementById('dl_st').style.color='var(--green)';
    document.getElementById('dl_st').textContent='Started on ESP32! Check Results tab. Refresh files in 5s.';
    setTimeout(loadFiles,5000);}
  catch(e){document.getElementById('dl_st').style.color='var(--red)';document.getElementById('dl_st').textContent='Error: '+e;}
}
async function doURLOTA(){
  const url=document.getElementById('ota_url').value.trim();
  if(!url){alert('Enter firmware URL first');return;}
  if(!confirm('Flash firmware from:\n'+url+'\n\nBoard will REBOOT. Continue?')) return;
  document.getElementById('ota_url_st').textContent='OTA started...';
  try{await fetch('/ota/url',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'url='+encodeURIComponent(url)});
    document.getElementById('ota_url_st').style.color='var(--green)';
    document.getElementById('ota_url_st').textContent='OTA in progress — watch Serial Monitor';}
  catch(e){document.getElementById('ota_url_st').textContent='Connection lost — board may be rebooting (normal!)';}
}
async function doOTA(){
  const f=document.getElementById('ota_f').files[0];
  if(!f){alert('Select .bin file');return;}
  document.getElementById('ota_st').textContent='Uploading...';
  const fd=new FormData();fd.append('firmware',f);
  try{const r=await fetch('/ota-update',{method:'POST',body:fd});document.getElementById('ota_st').textContent=await r.text();}
  catch(e){document.getElementById('ota_st').textContent='Error:'+e;}
}

// File upload — XMLHttpRequest required (fetch+FormData fails on ESP32 WebServer)
function fileChosen(inp){
  const f=inp.files[0];if(!f) return;
  document.getElementById('upl_fname').textContent=f.name+' ('+Math.round(f.size/1024*10)/10+'KB)';
  document.getElementById('upl_st').textContent='Ready: '+f.name;
  document.getElementById('upl_go').disabled=false;
}
function dropFile(ev){
  ev.preventDefault();
  const dt=new DataTransfer();dt.items.add(ev.dataTransfer.files[0]);
  document.getElementById('upl_f').files=dt.files;fileChosen(document.getElementById('upl_f'));
}
function doUpload(){
  const f=document.getElementById('upl_f').files[0];
  if(!f){document.getElementById('upl_st').textContent='Choose a file first!';return;}
  document.getElementById('upl_go').disabled=true;
  const pw=document.getElementById('upl_pw');pw.style.display='block';
  const pb=document.getElementById('upl_pb');pb.style.width='0%';pb.style.background='#58a6ff';
  const fd=new FormData();fd.append('file',f,f.name);
  const xhr=new XMLHttpRequest();xhr.open('POST','/upload',true);
  xhr.upload.onprogress=function(e){if(e.lengthComputable){const pct=Math.round(e.loaded/e.total*100);pb.style.width=pct+'%';document.getElementById('upl_st').textContent='Uploading: '+pct+'% ('+e.loaded+'/'+e.total+'B)';}};
  xhr.onload=function(){pb.style.width='100%';pb.style.background='#3fb950';document.getElementById('upl_st').textContent='✅ '+xhr.responseText;document.getElementById('upl_go').disabled=false;loadFiles();};
  xhr.onerror=function(){pb.style.background='#f85149';document.getElementById('upl_st').textContent='❌ Upload failed — check WiFi connection';document.getElementById('upl_go').disabled=false;};
  xhr.timeout=30000;xhr.ontimeout=function(){document.getElementById('upl_st').textContent='❌ Timed out';document.getElementById('upl_go').disabled=false;};
  xhr.send(fd);
}

function rPct(r){return Math.max(0,Math.min(100,((r+100)/70)*100));}
function rCol(r){if(r>=-50)return'#3fb950';if(r>=-65)return'#7ee787';if(r>=-75)return'#d29922';if(r>=-85)return'#f0883e';return'#f85149';}
function setBar(id,r){const el=document.getElementById(id);if(!el)return;el.style.width=rPct(r)+'%';el.style.background=rCol(r);}

let logLen=0;
async function poll(){
  try{
    const d=await(await fetch('/status')).json();
    document.getElementById('hdr_up').textContent='Up:'+d.uptime+'s';
    document.getElementById('hdr_heap').textContent='Heap:'+Math.round(d.heap/1024)+'KB';
    const wok=d.wifi.sta;
    const hw=document.getElementById('hdr_wifi');hw.className='chip '+(wok?'on':'off');hw.textContent='WiFi:'+(wok?d.wifi.sta_ip:'off');
    const hb=document.getElementById('hdr_ble');hb.className='chip '+(d.ble.connected?'on':'warn');hb.textContent='BLE:'+(d.ble.connected?'Connected':'Advertising');
    document.getElementById('bw').style.display=d.wifi.sta_oor?'block':'none';
    if(d.wifi.sta_oor) document.getElementById('bw_d').textContent=d.wifi.sta_last_r+'dBm ('+d.wifi.sta_rssi_q+') at '+d.wifi.sta_last_ts+'s';
    document.getElementById('bb').style.display=d.ble.oor?'block':'none';
    if(d.ble.oor) document.getElementById('bb_d').textContent=d.ble.last_ts+'s';
    document.getElementById('ov_sta').textContent=wok?d.wifi.sta_ip:'not connected';
    document.getElementById('ov_apip').textContent=d.wifi.ap_ip;
    document.getElementById('ov_apcl').textContent=d.wifi.ap_clients;
    const r=d.wifi.sta_rssi;
    document.getElementById('ov_rssi').textContent=wok?r+'dBm':'—';
    document.getElementById('ov_rssi_q').textContent=wok?d.wifi.sta_rssi_q:'—';
    setBar('bwifi',r);setBar('bwifi2',r);
    document.getElementById('wd_rssi').textContent=wok?r+' dBm':'—';
    document.getElementById('wd_rssi').style.color=wok?rCol(r):'var(--sub)';
    document.getElementById('wd_q').textContent=wok?d.wifi.sta_rssi_q:'Not connected';
    document.getElementById('wlk').style.display=d.wifi.sta_oor?'block':'none';
    document.getElementById('wlk_r').textContent=d.wifi.sta_last_r;
    document.getElementById('wlk_t').textContent=d.wifi.sta_last_ts;
    document.getElementById('ov_bci').textContent=d.ble.connected?'Connected':'Disconnected';
    document.getElementById('ov_badv').textContent=d.ble.advertising?'Yes':'Paused';
    document.getElementById('ov_bts').textContent=d.ble.last_ts>0?'Last seen: '+d.ble.last_ts+'s':'No connection yet';
    const brd=document.getElementById('ble_range_d');
    if(brd) brd.textContent=d.ble.oor?'OUT OF RANGE - last at '+d.ble.last_ts+'s':(d.ble.connected?'In range (connected)':'Not connected yet');
    document.getElementById('ov_up').textContent=d.uptime+'s';
    document.getElementById('ov_heap').textContent=Math.round(d.heap/1024)+' KB';
    document.getElementById('ov_mheap').textContent=Math.round(d.min_heap/1024)+' KB';
    document.getElementById('ov_temp').textContent=d.chip_temp.toFixed(1)+'°C';
    const cs=document.getElementById('cur_ssid');if(cs) cs.textContent=d.wifi.sta_ssid||'(none set)';
    const cm=document.getElementById('cur_mode');
    if(cm) cm.textContent=['📡 AP-Only','📶 STA-Only','🔗 AP+STA'][d.wifi.mode]||'—';
    ['btn_ap','btn_sta','btn_apsta'].forEach((id,i)=>{const el=document.getElementById(id);if(el) el.className='btn'+(i===d.wifi.mode?' blue':'');});
    const ws=d.ws;
    document.getElementById('ws_st').textContent=ws.run?'Running '+ws.dur+'s | Sent:'+ws.sent+' OK:'+ws.ok+' Err:'+ws.err:(ws.sent?'Stopped | Sent:'+ws.sent+' OK:'+ws.ok+' Err:'+ws.err:'Not running');
    const bs=d.bs;
    document.getElementById('bs_st').textContent=bs.run?'Running '+bs.dur+'s | Sent:'+bs.sent:(bs.sent?'Stopped | Sent:'+bs.sent:'Not running');
    const tb=document.getElementById('rtbl');tb.innerHTML='';
    (d.tests||[]).slice().reverse().forEach(t=>{
      const tr=document.createElement('tr');
      tr.innerHTML='<td>'+t.name+'</td><td><span class="badge '+t.status+'">'+t.status+'</span></td><td class="mono">'+t.detail+'</td><td class="ts">'+t.ts+'s</td>';
      tb.appendChild(tr);});
  }catch(e){console.warn(e);}
  try{const lt=await(await fetch('/logs')).text();if(lt.length!==logLen){logLen=lt.length;const lb=document.getElementById('logbox');lb.textContent=lt;lb.scrollTop=lb.scrollHeight;}}catch(e){}
}
poll();setInterval(poll,2000);
</script>
</body></html>
)HTML";
