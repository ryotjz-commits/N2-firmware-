#include "web_dashboard.h"
#include <WebServer.h>
#include "config.h"
#include "storage.h"
#include "relay.h"
#include "mqtt_manager.h"
#include "wifi_manager.h"
#include "blynk_manager.h"
#include "timer_schedule.h"
#include "time_manager.h"
#include "activity_log.h"
#include <esp_system.h>
#include <ArduinoJson.h>

WebServer server(WEB_PORT);
WebDashboard webDashboard;

static const String& page() {
  // Cache HTML besar sekali di heap; jangan alokasikan ulang pada setiap request.
  static String cachedPage;
  if (cachedPage.length()) return cachedPage;
  cachedPage.reserve(28000);
  cachedPage = R"HTML(<!doctype html>
<html lang="id" data-theme="dark">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#090e1a">
<title>N2 IOT · Smart Home</title>
<style>
:root{
  color-scheme:dark;
  --bg:#090e1a;
  --bg-glow:radial-gradient(ellipse 80% 50% at 50% -10%,rgba(45,212,165,.13),transparent 70%);
  --panel:#111827;
  --panel2:#182235;
  --panel-glass:rgba(17,24,39,.78);
  --text:#f1f5f9;
  --muted:#8fa0b8;
  --line:rgba(148,163,184,.14);
  --line-strong:rgba(148,163,184,.24);
  --accent:#2dd4a5;
  --accent-deep:#10b981;
  --accent-soft:rgba(45,212,165,.14);
  --accent2:#38bdf8;
  --danger:#f87171;
  --danger-soft:rgba(248,113,113,.12);
  --warn:#fbbf24;
  --shadow:0 16px 40px -12px rgba(0,0,0,.45);
  --shadow-sm:0 4px 14px rgba(0,0,0,.22);
  --radius:20px;
  --radius-sm:13px;
}
:root[data-theme="light"]{
  color-scheme:light;
  --bg:#f4f7fb;
  --bg-glow:radial-gradient(ellipse 80% 45% at 50% -10%,rgba(16,185,129,.12),transparent 70%);
  --panel:#ffffff;
  --panel2:#f1f5f9;
  --panel-glass:rgba(255,255,255,.84);
  --text:#0f172a;
  --muted:#64748b;
  --line:rgba(15,23,42,.08);
  --line-strong:rgba(15,23,42,.15);
  --accent:#059669;
  --accent-deep:#047857;
  --accent-soft:rgba(5,150,105,.1);
  --accent2:#0284c7;
  --danger:#dc2626;
  --danger-soft:rgba(220,38,38,.09);
  --warn:#d97706;
  --shadow:0 12px 32px -12px rgba(15,23,42,.12);
  --shadow-sm:0 2px 10px rgba(15,23,42,.05);
}

*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{scroll-behavior:smooth}
body{
  margin:0;
  min-height:100dvh;
  background:var(--bg);
  background-image:var(--bg-glow);
  background-repeat:no-repeat;
  color:var(--text);
  font:14.5px/1.55 Inter,system-ui,-apple-system,Segoe UI,Roboto,Arial,sans-serif;
  padding-bottom:calc(104px + env(safe-area-inset-bottom));
  transition:background .25s ease,color .25s ease;
}

.app{max-width:780px;margin:0 auto;padding:16px 16px 24px}

/* Top Header */
.top{
  display:flex;align-items:center;justify-content:space-between;gap:12px;
  padding:8px 4px 18px;
}
.brand{display:flex;align-items:center;gap:12px}
.logo{
  width:44px;height:44px;border-radius:15px;
  background:linear-gradient(135deg,var(--accent),var(--accent2));
  display:grid;place-items:center;color:#fff;font-weight:900;font-size:17px;
  letter-spacing:-1px;box-shadow:0 8px 22px -6px rgba(45,212,165,.45);
}
h1{font-size:19px;line-height:1.1;margin:0;font-weight:800;letter-spacing:-.2px}
.sub{font-size:11.5px;color:var(--muted);margin-top:3px;font-weight:500}
.top-actions{display:flex;gap:8px;align-items:center}

/* Buttons */
.iconbtn,.btn{
  border:1px solid var(--line);
  background:var(--panel);
  color:var(--text);
  border-radius:var(--radius-sm);
  padding:10px 14px;
  font:inherit;font-size:13px;font-weight:650;
  cursor:pointer;
  display:inline-flex;align-items:center;justify-content:center;gap:7px;
  transition:transform .12s ease,background .18s ease,border-color .18s ease,box-shadow .18s ease;
}
.iconbtn:hover,.btn:hover{border-color:var(--line-strong);background:var(--panel2)}
.iconbtn:active,.btn:active,.switch:active,.navbtn:active{transform:scale(.96)}
.iconbtn{width:42px;height:42px;padding:0;font-size:17px;border-radius:14px;box-shadow:var(--shadow-sm)}
.btn.primary{
  background:linear-gradient(135deg,var(--accent-deep),var(--accent));
  border-color:transparent;color:#fff;
  box-shadow:0 6px 18px -6px rgba(45,212,165,.48);
}
.btn.primary:hover{filter:brightness(1.06)}
.btn.danger{color:var(--danger);border-color:rgba(248,113,113,.28);background:var(--danger-soft)}
.btn.danger:hover{border-color:var(--danger)}
.btnrow{display:flex;flex-wrap:wrap;gap:9px;margin-top:14px}

/* Pages & Transitions */
.page{display:none;animation:pageIn .24s cubic-bezier(.22,1,.36,1)}
.page.active{display:block}
@keyframes pageIn{from{opacity:0;transform:translateY(8px)}to{opacity:1;transform:none}}
.pagehead{margin:2px 2px 16px}
.pagehead h2{font-size:22px;font-weight:800;letter-spacing:-.35px;margin:0 0 4px}
.pagehead p{margin:0;color:var(--muted);font-size:13px}

/* Panels / Cards */
.panel{
  background:var(--panel);
  border:1px solid var(--line);
  border-radius:var(--radius);
  padding:18px;
  margin:14px 0;
  box-shadow:var(--shadow);
}
.panel h3{font-size:15px;font-weight:750;margin:0 0 6px;letter-spacing:-.1px}
.panel > .muted{margin-top:0}

/* Live Status Pill Bar */
.statusline{
  display:flex;align-items:center;gap:9px;
  padding:11px 15px;
  margin-bottom:14px;
  border-radius:15px;
  background:var(--panel);
  border:1px solid var(--line);
  box-shadow:var(--shadow-sm);
  font-size:12.5px;color:var(--muted);font-weight:500;
}
.dot{
  width:9px;height:9px;border-radius:50%;
  background:var(--accent);display:inline-block;
  box-shadow:0 0 0 4px var(--accent-soft);
  animation:pulse 2.2s infinite;
}
@keyframes pulse{0%,100%{box-shadow:0 0 0 3px var(--accent-soft)}50%{box-shadow:0 0 0 6px transparent}}
.clockval{margin-left:auto;color:var(--text);font-variant-numeric:tabular-nums;font-weight:750;font-size:13.5px}

/* Relay Grid */
.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}
.relay{
  position:relative;overflow:hidden;
  background:var(--panel);
  border:1px solid var(--line);
  border-radius:20px;
  padding:15px;
  min-width:0;
  box-shadow:var(--shadow-sm);
  transition:border-color .22s ease,box-shadow .22s ease,transform .18s ease;
}
.relay::before{
  content:"";position:absolute;inset:0 auto auto 0;right:0;height:3px;
  background:transparent;transition:background .25s ease;
}
.relay.is-on{
  border-color:color-mix(in srgb,var(--accent) 42%,var(--line));
  box-shadow:0 10px 26px -10px rgba(45,212,165,.28);
}
.relay.is-on::before{background:linear-gradient(90deg,var(--accent),var(--accent2))}
.relaytop{display:flex;justify-content:space-between;align-items:flex-start;gap:8px}
.relayname{font-weight:750;font-size:14.5px;line-height:1.25;word-break:break-word}
.state{
  flex:0 0 auto;
  font-size:10.5px;font-weight:800;letter-spacing:.55px;
  padding:4px 9px;border-radius:99px;
  background:var(--panel2);color:var(--muted);
  border:1px solid var(--line);
}
.state.on{background:var(--accent-soft);color:var(--accent);border-color:color-mix(in srgb,var(--accent) 30%,transparent)}
.relaybottom{display:flex;flex-direction:column;gap:12px;margin-top:14px}
.relaymeta{font-size:11.5px;color:var(--muted);line-height:1.65;min-width:0}
.switch{
  width:100%;border:0;border-radius:12px;padding:10px 12px;
  background:linear-gradient(135deg,var(--accent-deep),var(--accent));
  color:#fff;font:inherit;font-size:12.5px;font-weight:750;
  cursor:pointer;white-space:nowrap;
  box-shadow:0 6px 16px -6px rgba(45,212,165,.45);
  transition:all .18s ease;
}
.switch.off{
  background:var(--panel2);color:var(--text);
  border:1px solid var(--line);box-shadow:none;
}
.switch.off:hover{border-color:var(--accent);color:var(--accent)}

/* Summary Card */
.summary-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-top:12px}
.statbox{
  background:var(--panel2);border:1px solid var(--line);
  border-radius:14px;padding:11px 10px;text-align:center;
}
.statbox strong{display:block;font-size:18px;font-weight:800;color:var(--text);font-variant-numeric:tabular-nums}
.statbox span{font-size:11px;color:var(--muted);font-weight:500}

/* Forms */
label{display:block;color:var(--muted);font-size:12px;font-weight:650;margin:12px 0 6px}
input,select{
  width:100%;padding:12px 13px;border-radius:12px;
  border:1px solid var(--line);background:var(--panel2);
  color:var(--text);font:inherit;font-size:14px;outline:none;
  transition:border-color .18s ease,box-shadow .18s ease;
}
input:focus,select:focus{border-color:var(--accent);box-shadow:0 0 0 3px var(--accent-soft)}
input[type=checkbox]{width:18px;height:18px;accent-color:var(--accent);vertical-align:middle;margin:0 8px 0 0}
.formgrid{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.muted{color:var(--muted);font-size:12.5px}
.password-wrap{display:flex;align-items:stretch;gap:8px}
.password-wrap input{flex:1;min-width:0;width:auto}
.password-toggle{min-width:74px;white-space:nowrap}

/* Schedule & Health Cards */
.schedule{
  background:var(--panel2);
  border:1px solid var(--line);
  border-radius:16px;
  padding:15px;
  margin:12px 0;
}
.schedulehead{display:flex;justify-content:space-between;align-items:center;gap:10px}
.schedulehead strong{font-size:14px;font-weight:750}
.schedinfo{font-size:12.5px;color:var(--muted);line-height:1.75;margin-top:10px}
.schedinfo .good{color:var(--accent);font-weight:650}
.schedinfo .bad{color:var(--danger);font-weight:650}
.metric-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;margin-top:12px}
.metric{
  background:var(--panel2);border:1px solid var(--line);
  border-radius:14px;padding:13px 14px;
}
.metric .muted{font-size:11.5px;margin-bottom:4px}
.metric strong{font-size:16px;font-weight:800;font-variant-numeric:tabular-nums}
.divider{height:1px;background:var(--line);margin:16px 0}
.notice{
  padding:12px 14px;
  background:var(--accent-soft);
  border:1px solid color-mix(in srgb,var(--accent) 24%,transparent);
  border-radius:14px;color:var(--text);font-size:12.5px;line-height:1.6;
}
.notice.warn{
  background:rgba(251,191,36,.1);
  border-color:rgba(251,191,36,.28);
}
.empty{color:var(--muted);font-size:13px;padding:10px 0}

/* Activity item */
.act-item{
  display:flex;gap:12px;align-items:flex-start;
  background:var(--panel2);border:1px solid var(--line);
  border-radius:14px;padding:12px 13px;margin:9px 0;
}
.act-ico{
  width:34px;height:34px;flex:0 0 34px;border-radius:11px;
  background:var(--panel);border:1px solid var(--line);
  display:grid;place-items:center;font-size:15px;
}

/* Floating Bottom Navigation Dock */
.nav{
  position:fixed;z-index:20;
  bottom:max(12px,env(safe-area-inset-bottom));
  left:50%;transform:translateX(-50%);
  width:min(calc(100% - 20px),620px);
  padding:6px;
  background:var(--panel-glass);
  backdrop-filter:blur(22px);-webkit-backdrop-filter:blur(22px);
  border:1px solid var(--line-strong);
  border-radius:22px;
  box-shadow:0 16px 40px -10px rgba(0,0,0,.42);
}
.navinner{display:grid;grid-template-columns:repeat(6,1fr);gap:2px}
.navbtn{
  border:0;background:transparent;color:var(--muted);
  padding:8px 2px 6px;border-radius:15px;font:inherit;cursor:pointer;
  display:flex;flex-direction:column;align-items:center;gap:3px;
  transition:all .18s ease;
}
.navbtn .ico{font-size:17px;line-height:1.1}
.navbtn small{font-size:10px;font-weight:650;letter-spacing:.1px}
.navbtn.active{color:var(--accent);background:var(--accent-soft)}

/* Toast Notification */
.toast{
  position:fixed;z-index:50;left:50%;bottom:calc(94px + env(safe-area-inset-bottom));
  transform:translate(-50%,14px);opacity:0;pointer-events:none;
  background:var(--panel);color:var(--text);
  border:1px solid var(--line-strong);
  padding:10px 16px;border-radius:99px;
  font-size:12.5px;font-weight:600;
  box-shadow:var(--shadow);
  transition:all .22s ease;max-width:calc(100% - 32px);text-align:center;
}
.toast.show{opacity:1;transform:translate(-50%,0)}
.toast.err{border-color:var(--danger);color:var(--danger)}

@media(min-width:650px){
  .app{padding-top:26px}
  .relaybottom{flex-direction:row;align-items:center;justify-content:space-between}
  .switch{width:auto;padding:9px 15px}
  .metric-grid{grid-template-columns:repeat(3,minmax(0,1fr))}
}
</style>
</head>
<body>
<div class="app">
  <header class="top">
    <div class="brand">
      <div class="logo">N2</div>
      <div>
        <h1>N2 IOT</h1>
        <div class="sub">Smart Home Control Panel</div>
      </div>
    </div>
    <div class="top-actions">
      <button class="iconbtn" id="themeBtn" onclick="toggleTheme()" aria-label="Ganti tema">☀</button>
    </div>
  </header>

  <section class="page active" id="page-home">
    <div class="pagehead">
      <h2>Kontrol Perangkat</h2>
      <p>Pantau dan kendalikan seluruh channel relay secara real-time.</p>
    </div>
    <div class="statusline">
      <i class="dot"></i>
      <span>Waktu ESP32</span>
      <strong class="clockval" id="clock">--:--:--</strong>
      <span id="timeStatus" class="state">TIME_INVALID</span>
    </div>
    <div class="grid" id="relays"><div class="empty">Memuat status relay...</div></div>
    <div class="panel">
      <h3>Ringkasan Sistem</h3>
      <div id="summary" class="muted">Mengambil status perangkat...</div>
      <div class="summary-grid">
        <div class="statbox"><strong id="sumOn">0/4</strong><span>Relay ON</span></div>
        <div class="statbox"><strong id="sumTimer">0</strong><span>Timer Aktif</span></div>
        <div class="statbox"><strong id="sumSched">0</strong><span>Jadwal Aktif</span></div>
      </div>
    </div>
  </section>

  <section class="page" id="page-timer">
    <div class="pagehead">
      <h2>Timer</h2>
      <p>Atur target relay dan durasi hitung mundur dalam menit.</p>
    </div>
    <div class="panel">
      <h3>Buat Timer Baru</h3>
      <div class="formgrid">
        <div>
          <label for="tc">Channel</label>
          <select id="tc"><option value="0">CH1</option><option value="1">CH2</option><option value="2">CH3</option><option value="3">CH4</option></select>
        </div>
        <div>
          <label for="tt">Target Relay</label>
          <select id="tt"><option value="1">Nyalakan (ON)</option><option value="0">Matikan (OFF)</option></select>
        </div>
      </div>
      <label for="td">Durasi (menit)</label>
      <input id="td" type="number" min="1" max="10080" step="1" value="1" placeholder="Contoh: 15">
      <div class="btnrow">
        <button class="btn primary" onclick="timer()">▶ Mulai Timer</button>
        <button class="btn" onclick="cancelTimer()">Batalkan Timer</button>
      </div>
      <p class="muted" style="margin:10px 0 0">Rentang durasi yang didukung: 1–10080 menit (maksimal 7 hari).</p>
    </div>
    <div class="panel">
      <h3>Status Timer per Channel</h3>
      <div id="timerStatus" class="empty">Memuat timer...</div>
    </div>
  </section>

  <section class="page" id="page-schedule">
    <div class="pagehead">
      <h2>Jadwal Harian</h2>
      <p>Setiap channel memiliki jadwal ON/OFF yang independen.</p>
    </div>
    <div class="notice">Jadwal mengikuti waktu WIB (UTC+7). NTP diperlukan setelah ESP32 boot. Jika internet terputus saat ESP32 tetap menyala, waktu berjalan dalam mode offline holdover.</div>
    <div id="schedules"><div class="empty">Memuat jadwal...</div></div>
  </section>

  <section class="page" id="page-wifi">
    <div class="pagehead">
      <h2>Koneksi Wi-Fi</h2>
      <p>Kelola jaringan router untuk koneksi internet dan sinkronisasi waktu.</p>
    </div>
    <div class="panel">
      <h3>Pindai Jaringan</h3>
      <div class="btnrow" style="margin-top:8px"><button class="btn" onclick="scan()">⌕ Scan Wi-Fi</button></div>
      <div id="nets" class="muted" style="margin-top:10px">Belum ada hasil pemindaian.</div>
      <div class="divider"></div>
      <label for="ssid">Nama Jaringan (SSID)</label>
      <input id="ssid" placeholder="Masukkan SSID">
      <label for="pass">Password Wi-Fi</label>
      <div class="password-wrap">
        <input id="pass" type="password" placeholder="Password jaringan" autocomplete="new-password">
        <button class="btn password-toggle" id="wifiPassToggle" type="button" onclick="toggleWifiPassword()" aria-label="Tampilkan password" aria-pressed="false">Lihat</button>
      </div>
      <div class="btnrow">
        <button class="btn primary" id="wifiSaveConnectBtn" onclick="saveAndConnectWifi()">Simpan &amp; Hubungkan</button>
      </div>
      <div id="wifiStatus" class="muted" style="margin-top:12px">Status koneksi belum dibaca.</div>
    </div>
    <div class="notice">AP <b>N2 IOT · 192.168.4.1</b> tetap aktif saat router tersambung. Karena ESP32 memakai satu radio untuk AP+STA, kanal AP dapat mengikuti kanal router; HP mungkin perlu tersambung ulang sekali. Agar dashboard tidak terganggu, SSID dapat dimasukkan manual tanpa Scan.</div>
  </section>

  <section class="page" id="page-monitor">
    <div class="pagehead">
      <h2>Monitoring</h2>
      <p>Pusat kesehatan perangkat dan riwayat aktivitas N2.</p>
    </div>
    <div class="panel">
      <h3>Device Health Center</h3>
      <p class="muted">Pemantauan kondisi ESP32 secara lokal. Data diperbarui setiap 5 detik.</p>
      <div id="healthStatus" class="notice" style="margin-top:10px">Mengambil data kesehatan perangkat...</div>
      <div class="metric-grid">
        <div class="metric"><div class="muted">Uptime</div><strong id="hUptime">--</strong></div>
        <div class="metric"><div class="muted">Wi-Fi RSSI</div><strong id="hRssi">--</strong></div>
        <div class="metric"><div class="muted">Free Heap</div><strong id="hHeap">--</strong></div>
        <div class="metric"><div class="muted">Min Heap</div><strong id="hMinHeap">--</strong></div>
        <div class="metric"><div class="muted">CPU</div><strong id="hCpu">--</strong></div>
        <div class="metric"><div class="muted">AP Clients</div><strong id="hAp">--</strong></div>
      </div>
      <div class="divider"></div>
      <div class="schedinfo" id="hDetails" style="margin-top:0">Detail perangkat belum tersedia.</div>
      <div class="divider"></div>
      <strong style="font-size:13px">Status Relay dan Otomatisasi</strong>
      <div id="hRelays" class="schedinfo">Memuat...</div>
      <div class="divider"></div>
      <div class="muted" id="hUpdated">Belum diperbarui.</div>
    </div>
    <div class="panel">
      <div class="schedulehead">
        <div>
          <h3 style="margin:0">Activity Log</h3>
          <div class="muted">Riwayat kejadian tersimpan di ESP32 (maksimal 24).</div>
        </div>
        <button class="btn" onclick="refreshActivity()">↻ Muat</button>
      </div>
      <div class="btnrow">
        <button class="btn danger" onclick="clearActivity()">Bersihkan Riwayat</button>
      </div>
      <div id="activityStatus" class="muted" style="margin-top:10px">Memuat riwayat aktivitas...</div>
      <div id="activityList" style="margin-top:10px"><div class="empty">Belum ada aktivitas.</div></div>
    </div>
  </section>

  <section class="page" id="page-system">
    <div class="pagehead">
      <h2>Pengaturan Sistem</h2>
      <p>Konfigurasi MQTT, backup, dan pemeliharaan perangkat. Konfigurasi Blynk lama hanya dipertahankan untuk kompatibilitas backup.</p>
    </div>
    <div class="panel">
      <h3>Nama Channel Relay</h3>
      <p class="muted">Ubah nama 4 channel sesuai perangkat. Tersimpan di ESP32 dan langsung tampil di dashboard, timer, serta jadwal.</p>
      <div id="channelNames"></div>
    </div>
    <div class="panel">
      <h3>Blynk IoT</h3>
      <p class="muted">Template Novia Home ditetapkan di firmware. Masukkan Auth Token perangkat.</p>
      <label for="token">Auth Token</label>
      <input id="token" type="password" placeholder="Masukkan Auth Token Blynk">
      <div class="btnrow">
        <button class="btn" onclick="saveBlynk()">Simpan Auth Token</button>
        <button class="btn primary" onclick="connectBlynk()">Hubungkan Blynk</button>
      </div>
      <div id="blynkStatus" class="muted" style="margin-top:12px">Status Blynk belum dibaca.</div>
    </div>
    <div class="panel">
      <h3>MQTT EMQX · Dual Communication</h3>
      <p class="muted">MQTT adalah jalur kontrol cloud utama. Jika router/broker offline, relay, timer, jadwal, tombol fisik, dan dashboard AP lokal tetap berjalan langsung.</p>
      <div class="formgrid">
        <div><label for="mqttDevice">Device ID</label><select id="mqttDevice"><option value="esp1">esp1</option><option value="esp2">esp2</option><option value="esp3">esp3</option><option value="esp4">esp4</option></select></div>
        <div><label for="mqttPort">Port TLS</label><input id="mqttPort" type="number" min="1" max="65535" value="8883"></div>
      </div>
      <label for="mqttHost">Broker Host</label><input id="mqttHost" value="zfff819f.aka.ap-southeast-1.emqxsl.com" autocomplete="off">
      <label for="mqttUser">Username EMQX perangkat</label><input id="mqttUser" placeholder="contoh: novia_esp1" autocomplete="username">
      <label for="mqttPass">Password EMQX perangkat</label><input id="mqttPass" type="password" placeholder="Masukkan password user perangkat" autocomplete="new-password">
      <details style="margin-top:12px"><summary class="muted">Sertifikat CA (opsional)</summary><p class="muted">Kosongkan untuk memakai DigiCert Global Root G2 bawaan firmware.</p><textarea id="mqttCa" rows="5" style="width:100%;padding:12px;border-radius:12px;border:1px solid var(--line);background:var(--panel2);color:var(--text);font:12px monospace" placeholder="-----BEGIN CERTIFICATE-----"></textarea></details>
      <div class="btnrow"><button class="btn" onclick="loadMqttStatus()">Muat Status MQTT</button><button class="btn primary" onclick="saveMqtt()">Simpan Konfigurasi MQTT</button></div>
      <div id="mqttStatus" class="muted" style="margin-top:12px">Status MQTT belum dibaca.</div>
      <div class="notice warn" style="margin-top:10px">Gunakan username/password khusus perangkat (mis. novia_esp1), bukan akun aplikasi novia_app. Jangan bagikan password.</div>
    </div>
    <div class="panel">
      <h3>Mapping Virtual Pin Relay</h3>
      <p class="muted">Samakan persis dengan Virtual Pin CH1–CH4 di aplikasi Novia Home. V4–V23 juga dipakai timer/jadwal N2. Jika salah satu pin rentang ini dipakai relay, APK otomatis menonaktifkan panel otomatisasi untuk perangkat tersebut.</p>
      <div class="formgrid">
        <div><label for="rvpin0">CH1 · Virtual Pin</label><input id="rvpin0" inputmode="numeric" maxlength="3" placeholder="0"></div>
        <div><label for="rvpin1">CH2 · Virtual Pin</label><input id="rvpin1" inputmode="numeric" maxlength="3" placeholder="1"></div>
        <div><label for="rvpin2">CH3 · Virtual Pin</label><input id="rvpin2" inputmode="numeric" maxlength="3" placeholder="2"></div>
        <div><label for="rvpin3">CH4 · Virtual Pin</label><input id="rvpin3" inputmode="numeric" maxlength="3" placeholder="3"></div>
      </div>
      <div class="btnrow">
        <button class="btn" onclick="loadBlynkMapping()">Muat Mapping</button>
        <button class="btn primary" onclick="saveBlynkMapping()">Simpan Mapping</button>
      </div>
      <div id="mappingStatus" class="muted" style="margin:10px 0 12px">Mapping firmware belum dibaca.</div>
      <div class="notice">Mapping disimpan di ESP32. Firmware dan APK harus memakai nomor pin yang sama.</div>
    </div>
    <div class="panel">
      <h3>Backup &amp; Restore</h3>
      <p class="muted">Simpan atau pulihkan konfigurasi N2 melalui file JSON. Mencakup Wi-Fi, token Blynk, konfigurasi MQTT/EMQX, mapping Virtual Pin, nama relay, jadwal, dan checkpoint timer.</p>
      <div class="notice warn" style="margin-top:10px"><b>PENTING:</b> File backup berisi password Wi-Fi, token Blynk, dan kredensial MQTT dalam bentuk teks biasa. Simpan secara pribadi dan jangan dibagikan.</div>
      <div class="notice" style="margin-top:8px">Pada Android melalui alamat lokal HTTP, browser biasanya mengunduh otomatis ke folder <b>Download</b>. Agar browser menanyakan lokasi penyimpanan, aktifkan <b>Ask where to save files</b> di setelan Chrome bagian Downloads. Pemilih folder langsung hanya tersedia pada browser yang mendukung File System Access API di secure context.</div>
      <div class="btnrow">
        <button class="btn primary" onclick="downloadBackup()">⬇ Backup Konfigurasi</button>
        <button class="btn" onclick="document.getElementById('restoreFile').click()">⬆ Pilih File Restore</button>
      </div>
      <input id="restoreFile" type="file" accept="application/json,.json" style="display:none" onchange="restoreBackup(this)">
      <div id="backupStatus" class="muted" style="margin-top:10px">Backup hanya berisi konfigurasi; riwayat aktivitas dan status relay tidak disertakan.</div>
    </div>
    <div class="panel">
      <h3>Tampilan</h3>
      <p class="muted">Pilih tema dashboard sesuai kenyamanan mata.</p>
      <div class="btnrow">
        <button class="btn" onclick="setTheme('light')">☀ Light Mode</button>
        <button class="btn" onclick="setTheme('dark')">☾ Dark Mode</button>
      </div>
    </div>
    <div class="panel">
      <h3>Pemeliharaan</h3>
      <p class="muted">Restart perangkat atau hapus seluruh konfigurasi tersimpan.</p>
      <div class="btnrow">
        <button class="btn" onclick="restart()">↻ Restart ESP32</button>
        <button class="btn danger" onclick="resetAll()">Reset Semua Setting</button>
      </div>
    </div>
    <div class="panel">
      <h3>Informasi Perangkat</h3>
      <div class="muted" style="line-height:1.8">N2 IOT · ESP32 Dev Kit V1<br>Relay 4 channel · Active HIGH<br>Zona waktu: WIB (UTC+7)</div>
    </div>
  </section>
</div>

<nav class="nav" aria-label="Navigasi utama">
  <div class="navinner">
    <button class="navbtn active" data-page="home" onclick="showPage('home',this)"><span class="ico">⌂</span><small>Home</small></button>
    <button class="navbtn" data-page="timer" onclick="showPage('timer',this)"><span class="ico">◷</span><small>Timer</small></button>
    <button class="navbtn" data-page="schedule" onclick="showPage('schedule',this)"><span class="ico">▦</span><small>Jadwal</small></button>
    <button class="navbtn" data-page="wifi" onclick="showPage('wifi',this)"><span class="ico">⌁</span><small>Wi-Fi</small></button>
    <button class="navbtn" data-page="monitor" onclick="showPage('monitor',this)"><span class="ico">◉</span><small>Monitor</small></button>
    <button class="navbtn" data-page="system" onclick="showPage('system',this)"><span class="ico">⚙</span><small>Sistem</small></button>
  </div>
</nav>
<div class="toast" id="toast" role="status" aria-live="polite"></div>

<script>
const $=id=>document.getElementById(id);
let latest=null,toastTimer=null,refreshBusy=false,healthBusy=false,activityBusy=false,wifiSetupBusy=false;
function notify(msg,err=false){const t=$('toast');t.textContent=msg;t.className='toast show'+(err?' err':'');clearTimeout(toastTimer);toastTimer=setTimeout(()=>t.classList.remove('show'),3000)}
async function api(u,o={}){const controller=new AbortController();const timer=setTimeout(()=>controller.abort(),5000);try{const r=await fetch(u,{...o,signal:controller.signal,cache:'no-store'});let d={};try{d=await r.json()}catch(_){throw new Error('Respons ESP32 bukan JSON yang valid ('+r.status+').')}if(!r.ok)throw new Error(d.error||'Permintaan gagal ('+r.status+')');return d}catch(e){if(e.name==='AbortError')throw new Error('ESP32 tidak merespons dalam 5 detik. Periksa koneksi AP/Wi-Fi lalu muat ulang dashboard.');throw e}finally{clearTimeout(timer)}}
function setTheme(t){document.documentElement.dataset.theme=t;try{localStorage.setItem('n2iot-theme',t)}catch(_){}const b=$('themeBtn');if(b)b.textContent=t==='dark'?'☀':'☾';const m=document.querySelector('meta[name="theme-color"]');if(m)m.content=t==='dark'?'#090e1a':'#f4f7fb'}
function toggleTheme(){setTheme(document.documentElement.dataset.theme==='dark'?'light':'dark')}
let savedTheme='dark';try{savedTheme=localStorage.getItem('n2iot-theme')||'dark'}catch(_){}setTheme(savedTheme);
function toggleWifiPassword(){const field=$('pass'),button=$('wifiPassToggle');const show=field.type==='password';field.type=show?'text':'password';button.textContent=show?'Sembunyi':'Lihat';button.setAttribute('aria-label',show?'Sembunyikan password':'Tampilkan password');button.setAttribute('aria-pressed',show?'true':'false')}
function showPage(p,btn){document.querySelectorAll('.page').forEach(x=>x.classList.toggle('active',x.id==='page-'+p));document.querySelectorAll('.navbtn').forEach(x=>x.classList.toggle('active',x.dataset.page===p));window.scrollTo({top:0,behavior:'smooth'})}
function fmt(ms){let s=Math.ceil(ms/1000),h=Math.floor(s/3600),m=Math.floor((s%3600)/60),r=s%60;return h>0?[h,m,r].map(x=>String(x).padStart(2,'0')).join(':'):[m,r].map(x=>String(x).padStart(2,'0')).join(':')}
function timeText(m){return String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0')}
function esc(v){return String(v).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;').replaceAll("'",'&#39;')}
function channelName(i){return latest?.channels?.[i]?.name||('Relay '+(i+1))}
function renderChannelNames(){if(!latest)return;const timerChannel=$('tc').value;if(!$('channelNames').children.length)$('channelNames').innerHTML=latest.channels.map((c,i)=>`<label for="chname${i}">Channel ${i+1}</label><input id="chname${i}" maxlength="20" value="${esc(c.name)}" placeholder="Nama relay"><div class="btnrow" style="margin-top:8px"><button class="btn primary" onclick="saveChannelName(${i})">Simpan Nama</button></div>`).join('');latest.channels.forEach((c,i)=>{let el=$('chname'+i);if(document.activeElement!==el)el.value=c.name});$('tc').innerHTML=latest.channels.map((c,i)=>`<option value="${i}">${esc(c.name)}</option>`).join('');$('tc').value=timerChannel}
function scheduleCard(i){return `<article class="schedule"><div class="schedulehead"><strong id="schedname${i}">Relay ${i+1} · Jadwal Mandiri</strong><span class="state" id="sbadge${i}">Memuat</span></div><label style="display:flex;align-items:center;margin-top:12px"><input id="sen${i}" type="checkbox"><span>Aktifkan jadwal channel ini</span></label><div class="formgrid"><div><label for="son${i}">Waktu ON</label><input id="son${i}" type="time" value="07:00"></div><div><label for="sof${i}">Waktu OFF</label><input id="sof${i}" type="time" value="22:00"></div></div><div class="schedinfo" id="sinfo${i}">Memuat informasi jadwal...</div><div class="btnrow"><button class="btn primary" onclick="saveSchedule(${i})">Simpan Jadwal CH${i+1}</button></div></article>`}
$('schedules').innerHTML=[0,1,2,3].map(scheduleCard).join('');
async function refresh(){if(refreshBusy||wifiSetupBusy)return;refreshBusy=true;try{let d=await api('/api/state');latest=d;$('wifiStatus').textContent='Router: '+d.wifi.state+' · '+(d.wifi.connected?(d.wifi.ssid+' · '+d.wifi.ip):'belum terhubung')+' · AP: '+(d.wifi.apActive?'AKTIF':'menyiapkan')+' '+(d.wifi.apIp||'192.168.4.1')+' · Klien AP '+(d.wifi.apClients??0);$('blynkStatus').textContent='Blynk: '+d.blynk.state;let onCount=d.channels.filter(c=>c.relay).length;let timerCount=d.channels.filter(c=>c.timerActive).length;let schedCount=d.channels.filter(c=>c.scheduleActive).length;$('relays').innerHTML=d.channels.map((c,i)=>{let timer=c.timerActive?(c.timerPaused?'Timer ditahan · '+fmt(c.remainingMs):`Timer aktif · ${fmt(c.remainingMs)}`):'Timer nonaktif';let sched=c.scheduleActive?'Jadwal aktif':'Jadwal nonaktif';return `<article class="relay ${c.relay?'is-on':''}"><div class="relaytop"><span class="relayname">${esc(c.name)}</span><span class="state ${c.relay?'on':''}">${c.relay?'ON':'OFF'}</span></div><div class="relaybottom"><div class="relaymeta">${timer}<br>${sched}</div><button class="switch ${c.relay?'':'off'}" onclick="toggle(${i},${!c.relay})">${c.relay?'Matikan':'Nyalakan'}</button></div></article>`}).join('');$('summary').textContent=`Status perangkat terhubung · diperbarui otomatis setiap detik.`;$('sumOn').textContent=`${onCount}/4`;$('sumTimer').textContent=timerCount;$('sumSched').textContent=schedCount;
$('timerStatus').innerHTML=d.channels.map((c,i)=>`<div class="schedule"><div class="schedulehead"><strong>${esc(c.name)}</strong><span class="state ${c.timerActive&&!c.timerPaused?'on':''}">${c.timerPaused?'DITAHAN':(c.timerActive?'AKTIF':'OFF')}</span></div><div class="schedinfo">${c.timerActive?'Sisa waktu: <b>'+fmt(c.remainingMs)+'</b>':'Tidak ada timer berjalan'}<br>Relay: <b>${c.relay?'ON':'OFF'}</b></div></div>`).join('');
renderChannelNames();d.channels.forEach((c,i)=>{$('schedname'+i).textContent=c.name+' · Jadwal Mandiri';let en=$('sen'+i),on=$('son'+i),off=$('sof'+i);if(document.activeElement!==en)en.checked=c.scheduleActive;if(document.activeElement!==on)on.value=timeText(c.scheduleOn);if(document.activeElement!==off)off.value=timeText(c.scheduleOff);let badge=$('sbadge'+i),info=$('sinfo'+i);badge.textContent=c.scheduleActive?'AKTIF':'NONAKTIF';badge.className='state '+(c.scheduleActive?'on':'');if(!c.scheduleActive)info.innerHTML='<span class="bad">Jadwal nonaktif.</span> Relay tidak dikendalikan oleh jadwal.';else if(!c.clockValid)info.innerHTML='<span class="bad">Menunggu sinkronisasi waktu NTP.</span>';else{let phase=c.windowActive?'Periode ON sedang berjalan':'Di luar periode ON';let next=c.minutesToChange>0?`<br>Pergantian berikutnya: <b>${c.nextOn?'ON':'OFF'}</b> dalam ${c.minutesToChange} menit`:'<br>Jam ON dan OFF sama; tidak ada pergantian.';info.innerHTML=`<span class="good">Jadwal aktif</span><br>Waktu ON: <b>${timeText(c.scheduleOn)}</b> · Waktu OFF: <b>${timeText(c.scheduleOff)}</b><br>Fase jadwal: ${phase}${next}<br>Status relay saat ini: <b>${c.relay?'ON':'OFF'}</b>`}});$('clock').textContent=d.time.localTime||'Waktu belum valid';$('timeStatus').textContent=d.time.status;$('timeStatus').className='state '+(d.time.valid?'on':'');
}catch(e){$('summary').textContent='Gagal membaca status perangkat: '+e.message;$('relays').innerHTML='<div class="empty">Gagal memuat relay: '+esc(e.message)+'</div>'}finally{refreshBusy=false}}
async function saveChannelName(ch){let name=$('chname'+ch).value.trim();if(!name){notify('Nama channel tidak boleh kosong',true);return}try{await api('/api/channelname?ch='+ch+'&name='+encodeURIComponent(name),{method:'POST'});await refresh();notify('Nama channel berhasil disimpan')}catch(e){notify('Gagal menyimpan nama: '+e.message,true)}}
async function toggle(c,s){try{await api(`/api/relay?ch=${c}&state=${s?1:0}`,{method:'POST'});refresh()}catch(e){notify(e.message,true)}}
async function scan(){$('nets').textContent='Memeriksa izin scan...';try{let a=await api('/api/scan');if(a.busy){$('nets').textContent=a.reason||'Scan ditunda agar AP tetap stabil. Masukkan SSID manual.';return}for(let i=0;i<20&&a.scanning;i++){await new Promise(r=>setTimeout(r,500));a=await api('/api/scan')}$('nets').innerHTML=(a.networks||[]).map(n=>`<button class="btn" style="margin:4px 4px 0 0" data-ssid="${String(n.ssid).replaceAll('&','&amp;').replaceAll('\"','&quot;').replaceAll('<','&lt;')}" onclick="$('ssid').value=this.dataset.ssid">${String(n.ssid).replaceAll('<','&lt;')} · ${n.rssi} dBm</button>`).join('')||'Tidak ditemukan jaringan.'}catch(e){$('nets').textContent='Scan gagal: '+e.message}}
async function saveAndConnectWifi(){const btn=$('wifiSaveConnectBtn'),ssid=$('ssid').value,pass=$('pass').value;if(!ssid.length||ssid.length>32){notify('SSID wajib diisi (maksimal 32 karakter).',true);return}if(pass.length>63||(pass.length>0&&pass.length<8)){notify('Password Wi-Fi harus kosong untuk jaringan terbuka atau 8–63 karakter.',true);return}btn.disabled=true;btn.textContent='Menyimpan...';wifiSetupBusy=true;$('wifiStatus').textContent='Langkah 1/2: menyimpan kredensial Wi-Fi...';try{await api('/api/wifi',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body:new URLSearchParams({ssid,pass})});$('wifiStatus').textContent='Langkah 2/2: kredensial tersimpan. Memulai koneksi router tanpa mematikan AP...';await api('/api/wifi/connect',{method:'POST'});$('pass').value='';notify('Kredensial tersimpan. ESP32 sedang menghubungkan router; AP lokal tetap aktif.');setTimeout(()=>{wifiSetupBusy=false;refresh().catch(()=>{});refreshHealth().catch(()=>{})},15000)}catch(e){wifiSetupBusy=false;notify('Proses Wi-Fi gagal: '+e.message,true);$('wifiStatus').textContent=e.message}finally{btn.disabled=false;btn.textContent='Simpan & Hubungkan'}}
async function saveBlynk(){if(!$('token').value.trim()){notify('Auth Token belum diisi',true);return}try{await api('/api/blynk',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body:new URLSearchParams({token:$('token').value.trim()})});$('token').value='';notify('Auth Token disimpan. Tekan Hubungkan Blynk.')}catch(e){notify(e.message,true)}}
async function loadBlynkMapping(){try{const d=await api('/api/blynk/mapping');d.pins.forEach((pin,i)=>$('rvpin'+i).value=String(pin));$('mappingStatus').textContent='Mapping aktif: '+d.pins.map((p,i)=>'CH'+(i+1)+'=V'+p).join(' · ')}catch(e){$('mappingStatus').textContent='Gagal membaca mapping: '+e.message}}
async function saveBlynkMapping(){const pins=[0,1,2,3].map(i=>$('rvpin'+i).value.trim());if(pins.some(v=>!/^\d{1,3}$/.test(v))){notify('Isi setiap Virtual Pin dengan angka 0–255.',true);return}const nums=pins.map(Number);if(nums.some(v=>v<0||v>255)||new Set(nums).size!==4){notify('Pin harus unik dan berada pada rentang V0–V255.',true);return}try{const d=await api('/api/blynk/mapping',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body:new URLSearchParams({pins:pins.join(',')})});$('mappingStatus').textContent='Tersimpan: '+d.pins.map((p,i)=>'CH'+(i+1)+'=V'+p).join(' · ');notify('Mapping relay berhasil disimpan')}catch(e){notify('Gagal menyimpan mapping: '+e.message,true)}}
async function connectBlynk(){try{await api('/api/blynk/connect',{method:'POST'});$('blynkStatus').textContent='Percobaan koneksi Blynk dimulai satu kali...';notify('Menghubungkan ke Blynk...')}catch(e){notify(e.message,true)}}
async function timer(){let minutes=Math.max(1,Math.min(10080,parseInt($('td').value||'1',10)));try{await api(`/api/timer?ch=${$('tc').value}&target=${$('tt').value}&minutes=${minutes}`,{method:'POST'});refresh();notify('Timer aktif: '+minutes+' menit')}catch(e){notify(e.message,true)}}
async function cancelTimer(){try{await api('/api/timercancel?ch='+$('tc').value,{method:'POST'});refresh();notify('Timer dibatalkan')}catch(e){notify(e.message,true)}}
async function saveSchedule(ch){let a=$('son'+ch).value.split(':').map(Number),b=$('sof'+ch).value.split(':').map(Number),en=$('sen'+ch).checked;try{await api(`/api/schedule?ch=${ch}&en=${en?1:0}&on=${a[0]*60+a[1]}&off=${b[0]*60+b[1]}`,{method:'POST'});notify('Jadwal CH'+(ch+1)+' disimpan');refresh()}catch(e){notify('Gagal menyimpan jadwal: '+e.message,true)}}
async function restart(){if(!confirm('Restart ESP32 sekarang?'))return;try{await api('/api/restart',{method:'POST'});notify('ESP32 sedang restart...')}catch(e){}}
async function resetAll(){if(confirm('Hapus semua konfigurasi dan restart?')){try{await api('/api/reset',{method:'POST'})}catch(e){}}}
async function loadMqttStatus(){try{const d=await api('/api/mqtt/status');$('mqttStatus').textContent='MQTT '+(d.configured?'terkonfigurasi':'belum lengkap')+' · '+(d.connected?'TERHUBUNG':'belum terhubung')+' · '+d.state+' · Device '+(d.deviceId||'-');if(d.deviceId&&/^esp[1-4]$/.test(d.deviceId))$('mqttDevice').value=d.deviceId}catch(e){$('mqttStatus').textContent='Gagal membaca MQTT: '+e.message}}
async function saveMqtt(){const deviceId=$('mqttDevice').value,username=$('mqttUser').value.trim(),password=$('mqttPass').value,host=$('mqttHost').value.trim(),port=$('mqttPort').value,caCertificate=$('mqttCa').value.trim();if(!username||!password){notify('Username dan password MQTT wajib diisi',true);return}if(!host||!/^\d+$/.test(port)||Number(port)<1||Number(port)>65535){notify('Host atau port MQTT tidak valid',true);return}try{await api('/api/mqtt/config',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body:new URLSearchParams({deviceId,username,password,host,port,caCertificate})});$('mqttPass').value='';notify('Konfigurasi MQTT tersimpan. ESP32 akan mencoba terhubung saat Wi-Fi tersedia.');await loadMqttStatus()}catch(e){notify('Gagal menyimpan MQTT: '+e.message,true)}}
function bytesText(v){return (Number(v||0)/1024).toFixed(1)+' KB'}
function uptimeText(v){let s=Number(v||0),d=Math.floor(s/86400);s%=86400;let h=Math.floor(s/3600);s%=3600;let m=Math.floor(s/60);s%=60;return (d?d+'h ':'')+String(h).padStart(2,'0')+':'+String(m).padStart(2,'0')+':'+String(s).padStart(2,'0')}
async function refreshHealth(){if(healthBusy||wifiSetupBusy)return;healthBusy=true;try{let h=await api('/api/health');$('healthStatus').textContent='Perangkat aktif · '+(h.wifiConnected?'Wi-Fi terhubung':'Wi-Fi offline')+' · Blynk '+(h.blynkConnected?'terhubung':'tidak terhubung')+' · Waktu '+h.time.status;$('hUptime').textContent=uptimeText(h.uptimeSeconds);$('hRssi').textContent=h.wifiConnected?h.rssiDbm+' dBm':'Offline';$('hHeap').textContent=bytesText(h.freeHeap);$('hMinHeap').textContent=bytesText(h.minFreeHeap);$('hCpu').textContent=h.cpuMHz+' MHz';$('hAp').textContent=h.apStations+' perangkat';$('hDetails').innerHTML='Chip: <b>'+esc(h.chipModel)+'</b> · Revisi: <b>'+h.chipRevision+'</b><br>Reset terakhir: <b>'+esc(h.resetReason)+'</b><br>Ukuran firmware: <b>'+bytesText(h.sketchSize)+'</b> · Ruang OTA: <b>'+bytesText(h.freeSketchSpace)+'</b><br>PSRAM: <b>'+bytesText(h.psramSize)+'</b><br>Waktu ESP32: <b>'+esc(h.time.localTime||'Belum valid')+'</b> · Status: <b>'+esc(h.time.status)+'</b>';$('hRelays').innerHTML=h.relays.map(r=>'<div style="padding:7px 0;border-bottom:1px solid var(--line)"><b>CH'+(r.channel+1)+'</b> · '+(r.relay?'ON':'OFF')+' · Timer: '+(r.timerActive?(r.timerPaused?'DITAHAN':'AKTIF'):'OFF')+' · Jadwal: '+(r.scheduleActive?'AKTIF':'OFF')+(r.timerActive?' · Sisa '+fmt(r.remainingMs):'')+'</div>').join('');$('hUpdated').textContent='Pembaruan terakhir: '+new Date().toLocaleTimeString('id-ID')}catch(e){$('healthStatus').textContent='Gagal membaca Device Health: '+e.message}finally{healthBusy=false}}
function activityIcon(category){return ({RELAY:'⚡',TIMER:'◷',JADWAL:'▦',NETWORK:'⌁',BLYNK:'☁',TIME:'◷',SYSTEM:'⚙'})[category]||'•'}
function activityTime(e){if(e.epoch>0)return new Date(e.epoch*1000).toLocaleString('id-ID');return 'Uptime '+uptimeText(e.uptimeSeconds)}
async function refreshActivity(){if(activityBusy||wifiSetupBusy)return;activityBusy=true;try{let d=await api('/api/events');$('activityStatus').textContent=d.count+' kejadian tersimpan · maksimal 24';$('activityList').innerHTML=d.events.length?d.events.map(e=>`<div class="act-item"><div class="act-ico">${activityIcon(e.category)}</div><div style="min-width:0;flex:1"><div class="schedulehead"><strong>${esc(e.category)}</strong><span class="muted" style="font-size:11px">${esc(activityTime(e))}</span></div><div class="schedinfo" style="margin-top:4px">${esc(e.message)}</div></div></div>`).join(''):'<div class="empty">Belum ada aktivitas yang tercatat.</div>'}catch(e){$('activityStatus').textContent='Gagal membaca riwayat: '+e.message}finally{activityBusy=false}}
async function clearActivity(){if(!confirm('Bersihkan riwayat aktivitas? Konfigurasi perangkat tidak akan terhapus.'))return;try{await api('/api/events/clear',{method:'POST'});await refreshActivity();notify('Riwayat aktivitas dibersihkan')}catch(e){notify('Gagal membersihkan riwayat: '+e.message,true)}}
async function downloadBackup(){
 const status=$('backupStatus');
 status.textContent='Menyiapkan file backup dari ESP32...';
 try{
  const response=await fetch('/api/backup',{method:'GET',cache:'no-store'});
  if(!response.ok){let message='Server menolak permintaan backup ('+response.status+')';try{const err=await response.json();message=err.error||message}catch(_){}throw new Error(message)}
  const data=await response.json();
  if(data.product!=='N2-IOT'||data.schemaVersion!==1||!Array.isArray(data.channels)||data.channels.length!==4)throw new Error('Data backup dari ESP32 tidak lengkap atau formatnya tidak dikenal.');
  const blob=new Blob([JSON.stringify(data,null,2)],{type:'application/json'});
  const filename='N2-IOT-backup-'+new Date().toISOString().replace(/[:.]/g,'-')+'.json';
  if(window.showSaveFilePicker){
   const handle=await window.showSaveFilePicker({suggestedName:filename,types:[{description:'Backup konfigurasi N2 IOT',accept:{'application/json':['.json']}}]});
   const writable=await handle.createWritable();await writable.write(blob);await writable.close();
   status.textContent='Backup berhasil disimpan: '+(handle.name||filename);
  }else{
   const url=URL.createObjectURL(blob),a=document.createElement('a');a.href=url;a.download=filename;a.style.display='none';document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),30000);
   status.textContent='Backup berhasil diunduh. Periksa folder Download; jika ingin memilih lokasi setiap kali, aktifkan Ask where to save files pada setelan Downloads browser.';
  }
  notify('Backup berhasil diunduh');
 }catch(e){if(e.name==='AbortError'){status.textContent='Penyimpanan backup dibatalkan.';return}status.textContent='Backup gagal: '+e.message;notify('Backup gagal: '+e.message,true)}
}
async function restoreBackup(input){
 const file=input.files&&input.files[0];if(!file)return;
 const status=$('backupStatus');
 try{
  if(!/\.json$/i.test(file.name)&&file.type!=='application/json')throw new Error('Pilih file backup berformat .json.');
  if(file.size>65536)throw new Error('Ukuran file terlalu besar (maksimal 64 KB).');
  const raw=await file.text();const data=JSON.parse(raw);
  if(data.product!=='N2-IOT'||data.schemaVersion!==1||!Array.isArray(data.channels)||data.channels.length!==4)throw new Error('File bukan backup N2 IOT yang didukung.');
  if(!confirm('Pulihkan konfigurasi dari '+file.name+'? Konfigurasi tersimpan di ESP32 akan diganti dan perangkat akan restart.'))return;
  status.textContent='Mengirim konfigurasi ke ESP32...';
  const response=await fetch('/api/restore',{method:'POST',headers:{'Content-Type':'application/json'},body:raw});
  let result={};try{result=await response.json()}catch(_){}
  if(!response.ok||result.ok!==true)throw new Error(result.error||'ESP32 menolak file backup ('+response.status+').');
  status.textContent='Restore berhasil. ESP32 sedang restart; tunggu perangkat aktif kembali.';
  notify('Restore berhasil! ESP32 sedang restart...');
 }catch(e){status.textContent='Restore gagal: '+e.message;notify('Restore gagal: '+e.message,true)}
 finally{input.value=''}
}
// WebServer ESP32 melayani request secara serial. Muat endpoint awal berurutan
// agar dashboard tidak membanjiri server dengan lima request paralel.
setInterval(refresh,5000);setInterval(refreshHealth,15000);setInterval(refreshActivity,30000);
async function initialDashboardLoad(){await refresh();await refreshHealth();await refreshActivity();await loadBlynkMapping();await loadMqttStatus()}
initialDashboardLoad();
</script>
</body>
</html>)HTML";
  return cachedPage;
}

static void sendJson(const String& s) { server.send(200, "application/json", s); }

static const char* resetReasonName(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON: return "POWERON";
    case ESP_RST_EXT: return "EXTERNAL_RESET";
    case ESP_RST_SW: return "SOFTWARE_RESET";
    case ESP_RST_PANIC: return "PANIC";
    case ESP_RST_INT_WDT: return "INTERRUPT_WDT";
    case ESP_RST_TASK_WDT: return "TASK_WDT";
    case ESP_RST_WDT: return "WATCHDOG";
    case ESP_RST_DEEPSLEEP: return "DEEP_SLEEP";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    case ESP_RST_SDIO: return "SDIO";
    default: return "UNKNOWN";
  }
}

static String healthJson() {
  String j;
  j.reserve(1500);
  j = "{\"schemaVersion\":1,\"uptimeSeconds\":";
  j += String((uint32_t)(millis() / 1000UL));
  j += ",\"chipModel\":\""; j += ESP.getChipModel(); j += "\"";
  j += ",\"chipRevision\":"; j += String(ESP.getChipRevision());
  j += ",\"cpuMHz\":"; j += String(ESP.getCpuFreqMHz());
  j += ",\"freeHeap\":"; j += String(ESP.getFreeHeap());
  j += ",\"minFreeHeap\":"; j += String(ESP.getMinFreeHeap());
  j += ",\"heapSize\":"; j += String(ESP.getHeapSize());
  j += ",\"psramSize\":"; j += String(ESP.getPsramSize());
  j += ",\"sketchSize\":"; j += String(ESP.getSketchSize());
  j += ",\"freeSketchSpace\":"; j += String(ESP.getFreeSketchSpace());
  const bool wifiUp = wifiManager.connected();
  j += ",\"wifiConnected\":"; j += wifiUp ? "true" : "false";
  j += ",\"rssiDbm\":"; j += String(wifiUp ? WiFi.RSSI() : 0);
  j += ",\"apStations\":"; j += String(WiFi.softAPgetStationNum());
  j += ",\"blynkConnected\":"; j += blynkManager.connected() ? "true" : "false";
  j += ",\"mqttConnected\":"; j += mqttManager.connected() ? "true" : "false";
  j += ",\"resetReason\":\""; j += resetReasonName(esp_reset_reason()); j += "\"";
  j += ",\"time\":"; j += timeManager.statusJson();
  j += ",\"relays\":[";
  for (uint8_t i = 0; i < RELAY_COUNT; ++i) {
    if (i) j += ",";
    uint32_t remaining = 0;
    const bool timerActive = timerSchedule.getTimerStatus(i, remaining);
    const bool scheduleActive = timerSchedule.getScheduleStatus(i);
    j += "{\"channel\":"; j += String(i);
    j += ",\"relay\":"; j += relay.getRelay(i) ? "true" : "false";
    j += ",\"timerActive\":"; j += timerActive ? "true" : "false";
    j += ",\"timerPaused\":"; j += timerSchedule.isTimerPaused(i) ? "true" : "false";
    j += ",\"remainingMs\":"; j += String(remaining);
    j += ",\"scheduleActive\":"; j += scheduleActive ? "true" : "false"; j += "}";
  }
  j += "]}";
  return j;
}

void WebDashboard::begin() {
  server.on("/", HTTP_GET, [] { server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0"); server.sendHeader("Pragma", "no-cache"); server.send(200, "text/html; charset=utf-8", page()); });
  server.on("/api/state", HTTP_GET, [] {
    // Buffer disiapkan sekali per request agar String tidak tumbuh berulang
    // melalui banyak realloc saat dashboard polling.
    String s;
    s.reserve(2200);
    s = "{\"channels\":[";
    for (uint8_t i = 0; i < RELAY_COUNT; ++i) {
      if (i) s += ",";
      uint32_t remaining = 0;
      const bool timerActive = timerSchedule.getTimerStatus(i, remaining);
      ChannelSchedule sc;
      bool window = false, nextOn = false;
      uint16_t until = 0;
      const bool clockValid = timerSchedule.getScheduleInfo(i, sc, window, until, nextOn);
      char key[8]; snprintf(key, sizeof(key), "chname%u", i);
      String name = storage.getString(key, String("Relay ") + String(i + 1));
      s += "{\"name\":\"";
      for (size_t n = 0; n < name.length(); ++n) {
        const char c = name[n];
        if (c == '\\' || c == '\"') s += '\\';
        if ((uint8_t)c >= 0x20) s += c;
      }
      s += "\",\"blynkVpin\":"; s += String(storage.getRelayVPin(i));
      s += ",\"relay\":"; s += relay.getRelay(i) ? "true" : "false";
      s += ",\"timerActive\":"; s += timerActive ? "true" : "false";
      s += ",\"timerPaused\":"; s += timerSchedule.isTimerPaused(i) ? "true" : "false";
      s += ",\"remainingMs\":"; s += String(remaining);
      s += ",\"scheduleActive\":"; s += sc.enabled ? "true" : "false";
      s += ",\"scheduleOn\":"; s += String(sc.onMinute);
      s += ",\"scheduleOff\":"; s += String(sc.offMinute);
      s += ",\"windowActive\":"; s += window ? "true" : "false";
      s += ",\"minutesToChange\":"; s += String(until);
      s += ",\"nextOn\":"; s += nextOn ? "true" : "false";
      s += ",\"clockValid\":"; s += clockValid ? "true" : "false";
      s += "}";
    }
    s += "],\"time\":"; s += timeManager.statusJson();
    s += ",\"wifi\":"; s += wifiManager.statusJson();
    s += ",\"blynk\":"; s += blynkManager.statusJson();
    s += "}";
    sendJson(s);
  });
  server.on("/api/mqtt/status", HTTP_GET, [] { sendJson(mqttManager.statusJson()); });
  server.on("/api/mqtt/config", HTTP_POST, [] {
    String device = server.arg("deviceId");
    String user = server.arg("username");
    String pass = server.arg("password");
    String ca = server.arg("caCertificate");
    String host = server.arg("host");
    uint16_t port = (uint16_t)server.arg("port").toInt();
    if (!mqttManager.saveConfig(device, user, pass, ca, host, port)) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"Konfigurasi MQTT tidak valid; periksa deviceId, kredensial, host, port, dan PEM CA.\"}");
      return;
    }
    sendJson("{\"ok\":true,\"message\":\"Konfigurasi MQTT tersimpan; koneksi akan dicoba otomatis.\"}");
  });
  server.on("/api/health", HTTP_GET, [] { sendJson(healthJson()); });
  server.on("/api/events", HTTP_GET, [] { sendJson(activityLog.toJson()); });
  server.on("/api/events/clear", HTTP_POST, [] { activityLog.clear(); sendJson("{\"ok\":true}"); });
  server.on("/api/backup", HTTP_GET, [] {
    DynamicJsonDocument doc(8192);
    doc["product"] = "N2-IOT";
    doc["schemaVersion"] = 1;
    doc["createdAtUptimeMs"] = (uint32_t)millis();
    JsonObject wifi = doc.createNestedObject("wifi");
    wifi["ssid"] = storage.getString("wifi_ssid");
    wifi["password"] = storage.getString("wifi_pass");
    doc["blynkToken"] = storage.getString("blynk_token");
    JsonObject mqtt = doc.createNestedObject("mqtt");
    mqtt["deviceId"] = storage.getString("mqtt_device", "esp1");
    mqtt["host"] = storage.getString("mqtt_host");
    mqtt["port"] = storage.getString("mqtt_port", "8883");
    mqtt["username"] = storage.getString("mqtt_user");
    mqtt["password"] = storage.getString("mqtt_pass");
    mqtt["caCertificate"] = storage.getString("mqtt_ca");
    JsonArray channels = doc.createNestedArray("channels");
    for (uint8_t i = 0; i < 4; i++) {
      JsonObject c = channels.createNestedObject();
      c["name"] = storage.getString((String("chname") + i).c_str(), String("Relay ") + String(i + 1));
      c["blynkVpin"] = storage.getRelayVPin(i);
      ChannelSchedule sc = storage.getSchedule(i);
      JsonObject sch = c.createNestedObject("schedule");
      sch["enabled"] = sc.enabled;
      sch["onMinute"] = sc.onMinute;
      sch["offMinute"] = sc.offMinute;
      ChannelTimer t = storage.getTimer(i);
      uint32_t currentRemaining = 0;
      bool currentActive = timerSchedule.getTimerStatus(i, currentRemaining);
      JsonObject tim = c.createNestedObject("timer");
      tim["active"] = currentActive;
      tim["target"] = t.target;
      tim["remainingMs"] = currentActive ? currentRemaining : 0;
    }
    String out;
    serializeJson(doc, out);
    server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    server.sendHeader("Pragma", "no-cache");
    server.sendHeader("Content-Disposition", "attachment; filename=\"N2-IOT-backup.json\"");
    server.send(200, "application/json", out);
  });
  server.on("/api/restore", HTTP_POST, [] {
    if (!server.hasArg("plain")) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"file JSON kosong\"}"); return; }
    DynamicJsonDocument doc(8192);
    DeserializationError err = deserializeJson(doc, server.arg("plain"));
    if (err || doc["product"] != "N2-IOT" || doc["schemaVersion"] != 1) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"format backup tidak valid atau versi tidak didukung\"}");
      return;
    }
    JsonObject wifi = doc["wifi"];
    JsonArray channels = doc["channels"];
    if (!doc["wifi"].is<JsonObject>() ||
        !wifi["ssid"].is<const char*>() ||
        !wifi["password"].is<const char*>() ||
        !doc["blynkToken"].is<const char*>() ||
        channels.size() != 4) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"struktur konfigurasi tidak lengkap\"}");
      return;
    }
    String ssid = wifi["ssid"].as<String>(), pass = wifi["password"].as<String>(), token = doc["blynkToken"].as<String>();
    if (ssid.length() > 32 || pass.length() > 64 || token.length() > 256) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"panjang kredensial tidak valid\"}");
      return;
    }
    for (uint8_t i = 0; i < 4; i++) {
      JsonObject c = channels[i];
      JsonObject sc = c["schedule"];
      JsonObject tm = c["timer"];
      if (!channels[i].is<JsonObject>() ||
          !c["name"].is<const char*>() ||
          !c["schedule"].is<JsonObject>() ||
          !c["timer"].is<JsonObject>() ||
          !sc["enabled"].is<bool>() ||
          !sc["onMinute"].is<uint16_t>() ||
          !sc["offMinute"].is<uint16_t>() ||
          !tm["active"].is<bool>() ||
          !tm["target"].is<bool>() ||
          !tm["remainingMs"].is<uint32_t>() ||
          c["name"].as<String>().length() > 20 ||
          sc["onMinute"].as<int>() >= 1440 ||
          sc["offMinute"].as<int>() >= 1440 ||
          tm["remainingMs"].as<uint32_t>() > 604800000UL) {
        server.send(400, "application/json", "{\"ok\":false,\"error\":\"data channel atau timer tidak valid\"}");
        return;
      }
    }
    uint8_t restoredPins[4];
    for (uint8_t i = 0; i < 4; i++) {
      JsonObject c = channels[i];
      const int pin = c.containsKey("blynkVpin") ? c["blynkVpin"].as<int>() : i;
      if (pin < 0 || pin > 255) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"mapping Virtual Pin backup tidak valid\"}"); return; }
      for (uint8_t j = 0; j < i; j++) if (restoredPins[j] == pin) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"mapping Virtual Pin backup duplikat\"}"); return; }
      restoredPins[i] = (uint8_t)pin;
    }
    if (!storage.isReady()) {
      server.send(503, "application/json", "{\"ok\":false,\"error\":\"NVS tidak tersedia; restore dibatalkan tanpa mengubah konfigurasi\"}");
      return;
    }
    // MQTT object bersifat opsional agar backup schema V1 lama tetap dapat dipulihkan.
    String mqttDevice = "esp1", mqttHost = "", mqttPort = "8883", mqttUser = "", mqttPass = "", mqttCa = "";
    if (doc.containsKey("mqtt")) {
      // Periksa tipe pada JsonVariant sebelum dikonversi menjadi JsonObject.
      // JsonObject (ArduinoJson 7) tidak menyediakan is<T>(); pemeriksaan
      // tipe harus dilakukan pada JsonVariant milik dokumen.
      if (!doc["mqtt"].is<JsonObject>()) {
        server.send(400, "application/json", "{\"ok\":false,\"error\":\"konfigurasi MQTT harus berupa object JSON\"}"); return;
      }
      JsonObject m = doc["mqtt"].as<JsonObject>();
      if (!m["deviceId"].is<const char*>() || !m["host"].is<const char*>() ||
          !m["port"].is<const char*>() || !m["username"].is<const char*>() ||
          !m["password"].is<const char*>() || !m["caCertificate"].is<const char*>()) {
        server.send(400, "application/json", "{\"ok\":false,\"error\":\"konfigurasi MQTT backup tidak valid\"}"); return;
      }
      mqttDevice = m["deviceId"].as<String>(); mqttHost = m["host"].as<String>();
      mqttPort = m["port"].as<String>(); mqttUser = m["username"].as<String>();
      mqttPass = m["password"].as<String>(); mqttCa = m["caCertificate"].as<String>();
      const long parsedPort = mqttPort.toInt();
      bool deviceIdValid = mqttDevice.length() > 0 && mqttDevice.length() <= 24;
      for (size_t k = 0; k < mqttDevice.length(); ++k) {
        const char ch = mqttDevice[k];
        if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-')) deviceIdValid = false;
      }
      String normalizedCa = mqttCa; normalizedCa.trim();
      const bool caValid = !normalizedCa.length() ||
        (normalizedCa.startsWith("-----BEGIN CERTIFICATE-----") && normalizedCa.indexOf("-----END CERTIFICATE-----") >= 0);
      if (!deviceIdValid || mqttHost.length() > 253 || mqttPort.length() > 5 ||
          parsedPort < 1 || parsedPort > 65535 || mqttUser.length() > 128 ||
          mqttPass.length() > 256 || mqttCa.length() > 4096 || !caValid) {
        server.send(400, "application/json", "{\"ok\":false,\"error\":\"nilai MQTT backup di luar batas atau CA PEM tidak valid\"}"); return;
      }
    }
    storage.putString("wifi_ssid", ssid);
    storage.putString("wifi_pass", pass);
    storage.putString("blynk_token", token);
    storage.putBool("blynk_validated", false);
    if (doc.containsKey("mqtt")) {
      storage.putString("mqtt_device", mqttDevice);
      storage.putString("mqtt_host", mqttHost);
      storage.putString("mqtt_port", mqttPort);
      storage.putString("mqtt_user", mqttUser);
      storage.putString("mqtt_pass", mqttPass);
      storage.putString("mqtt_ca", mqttCa);
    }
    blynkManager.invalidateSavedToken();
    for (uint8_t i = 0; i < 4; i++) {
      JsonObject c = channels[i];
      String name = c["name"].as<String>();
      storage.putString((String("chname") + i).c_str(), name);
      storage.setRelayVPin(i, restoredPins[i]);
      JsonObject sc = c["schedule"];
      ChannelSchedule schedule;
      schedule.enabled = sc["enabled"] | false;
      schedule.onMinute = sc["onMinute"].as<uint16_t>();
      schedule.offMinute = sc["offMinute"].as<uint16_t>();
      storage.setSchedule(i, schedule);
      JsonObject tm = c["timer"];
      ChannelTimer timer;
      timer.active = tm["active"] | false;
      timer.target = tm["target"] | false;
      timer.remainingMs = tm["remainingMs"].as<uint32_t>();
      storage.setTimer(i, timer);
    }
    activityLog.add("SYSTEM", "Konfigurasi dipulihkan dari file backup");
    server.send(200, "application/json", "{\"ok\":true,\"restart\":true}");
    server.client().stop();
    delay(300);
    ESP.restart();
  });
  server.on("/api/channelname", HTTP_POST, []() {
    if (!storage.isReady()) { server.send(503, "application/json", "{\"ok\":false,\"error\":\"NVS tidak tersedia\"}"); return; }
    int ch = server.arg("ch").toInt();
    String name = server.arg("name");
    name.trim();
    if (ch < 0 || ch > 3 || !name.length() || name.length() > 20) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"nama tidak valid (1-20 karakter)\"}");
      return;
    }
    name.replace("\"", "");
    name.replace("\\", "");
    storage.putString((String("chname") + ch).c_str(), name);
    sendJson("{\"ok\":true}");
  });
  server.on("/api/relay", HTTP_POST, [] {
    int c = server.arg("ch").toInt();
    String raw = server.arg("state");
    if (c < 0 || c >= 4 || (raw != "0" && raw != "1")) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"parameter relay tidak valid\"}");
      return;
    }
    relay.setRelay((uint8_t)c, raw == "1", SRC_WEB);
    sendJson("{\"ok\":true}");
  });
  server.on("/api/scan", HTTP_GET, [] { sendJson(wifiManager.scanJson()); });
  server.on("/api/wifi", HTTP_POST, [] {
    if (!storage.isReady()) { server.send(503, "application/json", "{\"ok\":false,\"error\":\"NVS tidak tersedia\"}"); return; }
    String ssid = server.arg("ssid");
    String pass = server.arg("pass");
    if (!ssid.length() || ssid.length() > 32 || pass.length() > 63 || (pass.length() > 0 && pass.length() < 8)) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"SSID wajib 1-32 karakter; password kosong untuk jaringan terbuka atau 8-63 karakter.\"}");
      return;
    }
    storage.putString("wifi_ssid", ssid);
    storage.putString("wifi_pass", pass);
    sendJson("{\"ok\":true}");
  });
  server.on("/api/wifi/connect", HTTP_POST, [] {
    if (!wifiManager.connectSaved(true)) {
      server.send(409, "application/json", "{\"ok\":false,\"error\":\"SSID belum tersedia atau koneksi tidak dapat dimulai.\"}");
      return;
    }
    sendJson("{\"ok\":true}");
  });
  server.on("/api/blynk", HTTP_POST, [] {
    if (!storage.isReady()) { server.send(503, "application/json", "{\"ok\":false,\"error\":\"NVS tidak tersedia\"}"); return; }
    String token = server.arg("token");
    token.trim();
    if (!token.length()) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"token kosong\"}");
      return;
    }
    storage.putString("blynk_token", token);
    sendJson("{\"ok\":true}");
  });
  server.on("/api/blynk/mapping", HTTP_GET, [] {
    String j = "{\"pins\":[";
    for (uint8_t i = 0; i < RELAY_COUNT; i++) {
      if (i) j += ",";
      j += String(storage.getRelayVPin(i));
    }
    j += "]}";
    sendJson(j);
  });
  server.on("/api/blynk/mapping", HTTP_POST, [] {
    if (!storage.isReady()) { server.send(503, "application/json", "{\"ok\":false,\"error\":\"NVS tidak tersedia\"}"); return; }
    String raw = server.arg("pins");
    raw.trim();
    uint8_t pins[RELAY_COUNT];
    int start = 0;
    for (uint8_t i = 0; i < RELAY_COUNT; i++) {
      const int comma = raw.indexOf(',', start);
      String part;
      if (i < RELAY_COUNT - 1) {
        if (comma < 0) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"mapping harus berisi tepat empat pin\"}"); return; }
        part = raw.substring(start, comma);
        start = comma + 1;
      } else {
        if (comma >= 0) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"mapping harus berisi tepat empat pin\"}"); return; }
        part = raw.substring(start);
      }
      part.trim();
      if (part.length() == 0 || part.length() > 3) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"format mapping harus empat angka 0-255\"}"); return; }
      for (size_t k = 0; k < part.length(); k++) {
        if (!isDigit(part[k])) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"Virtual Pin harus berupa angka\"}"); return; }
      }
      const int value = part.toInt();
      if (value > 255) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"Virtual Pin harus berada pada rentang V0-V255\"}"); return; }
      pins[i] = (uint8_t)value;
    }
    for (uint8_t i = 0; i < RELAY_COUNT; i++) {
      for (uint8_t j = 0; j < i; j++) {
        if (pins[i] == pins[j]) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"Virtual Pin tidak boleh duplikat\"}"); return; }
      }
    }
    for (uint8_t i = 0; i < RELAY_COUNT; i++) storage.setRelayVPin(i, pins[i]);
    if (blynkManager.connected()) blynkManager.connectedSync();
    activityLog.add("BLYNK", "Mapping Virtual Pin relay diperbarui");
    String j = "{\"ok\":true,\"pins\":[";
    for (uint8_t i = 0; i < RELAY_COUNT; i++) {
      if (i) j += ",";
      j += String(pins[i]);
    }
    j += "]}";
    sendJson(j);
  });
  server.on("/api/blynk/connect", HTTP_POST, [] {
    if (!blynkManager.connectSaved()) {
      server.send(409, "application/json", "{\"ok\":false,\"error\":\"Permintaan koneksi Blynk sedang diproses.\"}");
      return;
    }
    sendJson("{\"ok\":true}");
  });
  server.on("/api/timer", HTTP_POST, [] {
    int ch = server.arg("ch").toInt();
    int target = server.arg("target").toInt();
    long minutes = server.arg("minutes").toInt();
    if (ch < 0 || ch >= 4 || (target != 0 && target != 1) || minutes < 1 || minutes > 10080) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"parameter timer tidak valid (durasi 1-10080 menit)\"}");
      return;
    }
    timerSchedule.startTimer((uint8_t)ch, target == 1, (uint32_t)minutes * 60000UL);
    sendJson("{\"ok\":true}");
  });
  server.on("/api/timercancel", HTTP_POST, [] {
    int ch = server.arg("ch").toInt();
    if (ch < 0 || ch >= 4) { server.send(400, "application/json", "{\"ok\":false,\"error\":\"channel tidak valid\"}"); return; }
    activityLog.add("TIMER", String("Timer CH") + String(ch + 1) + " dibatalkan melalui dashboard");
    timerSchedule.cancelTimer((uint8_t)ch);
    sendJson("{\"ok\":true}");
  });
  server.on("/api/schedule", HTTP_POST, [] {
    int ch = server.arg("ch").toInt();
    int en = server.arg("en").toInt();
    int on = server.arg("on").toInt();
    int off = server.arg("off").toInt();
    if (ch < 0 || ch >= 4 || (en != 0 && en != 1) || on < 0 || on >= 1440 || off < 0 || off >= 1440) {
      server.send(400, "application/json", "{\"ok\":false,\"error\":\"parameter jadwal tidak valid\"}");
      return;
    }
    timerSchedule.setSchedule((uint8_t)ch, en == 1, (uint16_t)on, (uint16_t)off);
    sendJson("{\"ok\":true}");
  });
  server.on("/api/restart", HTTP_POST, [] {
    activityLog.add("SYSTEM", "Perintah restart dari dashboard");
    sendJson("{\"ok\":true}");
    server.client().stop();
    ESP.restart();
  });
  server.on("/api/reset", HTTP_POST, [] {
    activityLog.add("SYSTEM", "Reset seluruh konfigurasi diminta dari dashboard");
    storage.clearAll();
    sendJson("{\"ok\":true}");
    server.client().stop();
    ESP.restart();
  });
  server.begin();
}

void WebDashboard::update() { server.handleClient(); }
