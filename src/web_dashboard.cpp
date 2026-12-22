#include "web_dashboard.h"
#include <WebServer.h>
#include "config.h"
#include "storage.h"
#include "relay.h"
#include "wifi_manager.h"
#include "blynk_manager.h"
#include "timer_schedule.h"
#include "time_manager.h"
#include "activity_log.h"
#include <esp_system.h>
#include <ArduinoJson.h>
WebServer server(WEB_PORT); WebDashboard webDashboard;
static String page(){return R"HTML(<!doctype html>
<html lang="id"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><meta name="theme-color" content="#0b1220"><title>N2 IOT</title>
<style>
:root{color-scheme:dark;--bg:#0b1220;--panel:#151f30;--panel2:#1c293d;--text:#edf3fb;--muted:#91a0b5;--line:#29384e;--accent:#27c99a;--accent2:#149b7b;--danger:#ef6b73;--shadow:0 12px 32px rgba(0,0,0,.18)}
:root[data-theme="light"]{color-scheme:light;--bg:#f2f5fa;--panel:#fff;--panel2:#f5f8fc;--text:#172235;--muted:#66758b;--line:#e1e7f0;--accent:#079b75;--accent2:#087e63;--danger:#d94c59;--shadow:0 10px 28px rgba(30,50,80,.08)}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:15px/1.5 Inter,system-ui,-apple-system,Segoe UI,Roboto,Arial,sans-serif;padding-bottom:92px;transition:background .2s,color .2s}.app{max-width:760px;margin:auto;padding:18px 16px 28px}.top{display:flex;align-items:center;justify-content:space-between;gap:12px;margin:4px 0 20px}.brand{display:flex;align-items:center;gap:11px}.logo{width:42px;height:42px;border-radius:14px;background:linear-gradient(145deg,var(--accent),#2476c8);display:grid;place-items:center;color:white;font-weight:900;letter-spacing:-1px;box-shadow:var(--shadow)}h1{font-size:20px;line-height:1.1;margin:0;letter-spacing:.2px}.sub{font-size:12px;color:var(--muted);margin-top:4px}.top-actions{display:flex;gap:8px}.iconbtn,.btn{border:1px solid var(--line);background:var(--panel2);color:var(--text);border-radius:12px;padding:10px 13px;font-weight:650;cursor:pointer}.iconbtn{width:42px;height:42px;padding:0;font-size:18px}.page{display:none;animation:fade .18s ease}.page.active{display:block}@keyframes fade{from{opacity:.55;transform:translateY(3px)}to{opacity:1;transform:none}}.pagehead{margin:6px 0 16px}.pagehead h2{font-size:22px;margin:0 0 3px}.pagehead p{margin:0;color:var(--muted);font-size:13px}.panel{background:var(--panel);border:1px solid var(--line);border-radius:18px;padding:16px;margin:12px 0;box-shadow:var(--shadow)}.panel h3{font-size:15px;margin:0 0 12px}.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:11px}.relay{background:var(--panel);border:1px solid var(--line);border-radius:17px;padding:14px;min-width:0}.relaytop{display:flex;justify-content:space-between;align-items:center}.relayname{font-weight:750}.state{font-size:11px;font-weight:800;letter-spacing:.5px;padding:4px 9px;border-radius:30px;background:var(--panel2);color:var(--muted)}.state.on{background:color-mix(in srgb,var(--accent) 16%,transparent);color:var(--accent)}.relaybottom{display:flex;align-items:center;justify-content:space-between;margin-top:14px;gap:8px}.relaymeta{font-size:11px;color:var(--muted);line-height:1.6;min-width:0}.switch{border:0;border-radius:11px;padding:9px 12px;background:var(--accent2);color:#fff;font-weight:750;cursor:pointer;white-space:nowrap}.switch.off{background:var(--panel2);color:var(--text);border:1px solid var(--line)}.btn.primary{background:var(--accent2);border-color:var(--accent2);color:white}.btn.danger{color:var(--danger)}.btnrow{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px}label{display:block;color:var(--muted);font-size:12px;font-weight:650;margin:10px 0 5px}input,select{width:100%;padding:12px;border-radius:11px;border:1px solid var(--line);background:var(--panel2);color:var(--text);font:inherit;outline:none}input:focus,select:focus{border-color:var(--accent)}input[type=checkbox]{width:19px;height:19px;accent-color:var(--accent);vertical-align:middle;margin-right:7px}.formgrid{display:grid;grid-template-columns:1fr 1fr;gap:10px}.muted{color:var(--muted);font-size:12px}.schedule{background:var(--panel2);border:1px solid var(--line);border-radius:15px;padding:14px;margin:11px 0}.schedulehead{display:flex;justify-content:space-between;align-items:center;gap:8px}.schedulehead strong{font-size:14px}.schedinfo{font-size:12px;color:var(--muted);line-height:1.75;margin-top:10px}.schedinfo .good{color:var(--accent)}.schedinfo .bad{color:var(--danger)}.divider{height:1px;background:var(--line);margin:15px 0}.nav{position:fixed;z-index:10;bottom:0;left:0;right:0;padding:8px 10px calc(8px + env(safe-area-inset-bottom));background:color-mix(in srgb,var(--panel) 92%,transparent);backdrop-filter:blur(18px);border-top:1px solid var(--line)}.navinner{max-width:600px;margin:auto;display:grid;grid-template-columns:repeat(6,1fr);gap:3px}.navbtn{border:0;background:transparent;color:var(--muted);padding:7px 2px 5px;border-radius:12px;font:inherit;cursor:pointer;display:flex;flex-direction:column;align-items:center;gap:3px}.navbtn .ico{font-size:19px;line-height:1.2}.navbtn small{font-size:10px;font-weight:650}.navbtn.active{color:var(--accent);background:color-mix(in srgb,var(--accent) 10%,transparent)}.notice{padding:11px 13px;background:var(--panel2);border:1px solid var(--line);border-radius:12px;color:var(--muted);font-size:12px}.statusline{display:flex;align-items:center;gap:7px;font-size:12px;color:var(--muted)}.dot{width:8px;height:8px;border-radius:50%;background:var(--accent);display:inline-block}.empty{color:var(--muted);font-size:13px;padding:8px 0}
@media(min-width:650px){.app{padding-top:28px}.grid{grid-template-columns:repeat(2,minmax(0,1fr))}}
.password-wrap{display:flex;align-items:stretch;gap:8px}.password-wrap input{flex:1;min-width:0;width:auto}.password-toggle{min-width:70px;white-space:nowrap}
</style></head><body><div class="app">
<header class="top"><div class="brand"><div class="logo">N2</div><div><h1>N2 IOT</h1><div class="sub">Smart home control panel</div></div></div><div class="top-actions"><button class="iconbtn" id="themeBtn" onclick="toggleTheme()" aria-label="Ganti tema">☀</button></div></header>
<section class="page active" id="page-home"><div class="pagehead"><h2>Kontrol perangkat</h2><p>Pantau dan kendalikan seluruh channel relay.</p></div><div class="statusline"><i class="dot"></i><span>Waktu ESP32</span><strong id="clock" style="margin-left:auto">--:--:--</strong><span id="timeStatus" class="state">TIME_INVALID</span></div><div class="grid" id="relays"><div class="empty">Memuat status relay...</div></div><div class="panel"><h3>Ringkasan sistem</h3><div id="summary" class="muted">Mengambil status perangkat...</div></div></section>
<section class="page" id="page-timer"><div class="pagehead"><h2>Timer</h2><p>Atur target relay dan durasi hitung mundur dalam menit.</p></div><div class="panel"><h3>Buat timer baru</h3><div class="formgrid"><div><label for="tc">Channel</label><select id="tc"><option value="0">CH1</option><option value="1">CH2</option><option value="2">CH3</option><option value="3">CH4</option></select></div><div><label for="tt">Target relay</label><select id="tt"><option value="1">Nyalakan (ON)</option><option value="0">Matikan (OFF)</option></select></div></div><label for="td">Durasi (menit)</label><input id="td" type="number" min="1" max="10080" step="1" value="1" placeholder="Contoh: 15"><div class="btnrow"><button class="btn primary" onclick="timer()">▶ Mulai Timer</button><button class="btn" onclick="cancelTimer()">Batalkan Timer</button></div><p class="muted">Rentang durasi yang didukung: 1–10080 menit (maksimal 7 hari).</p></div><div class="panel"><h3>Status timer per channel</h3><div id="timerStatus" class="empty">Memuat timer...</div></div></section>
<section class="page" id="page-schedule"><div class="pagehead"><h2>Jadwal harian</h2><p>Setiap channel memiliki jadwal ON/OFF yang independen.</p></div><div class="notice">Jadwal mengikuti waktu WIB (UTC+7). NTP diperlukan setelah ESP32 boot. Jika internet terputus saat ESP32 tetap menyala, waktu berjalan dalam mode offline holdover.</div><div id="schedules"><div class="empty">Memuat jadwal...</div></div></section>
<section class="page" id="page-wifi"><div class="pagehead"><h2>Koneksi Wi-Fi</h2><p>Kelola jaringan router untuk koneksi internet dan sinkronisasi waktu.</p></div><div class="panel"><h3>Pindai jaringan</h3><button class="btn" onclick="scan()">⌕ Scan Wi-Fi</button><div id="nets" class="muted" style="margin-top:10px">Belum ada hasil pemindaian.</div><div class="divider"></div><label for="ssid">Nama jaringan (SSID)</label><input id="ssid" placeholder="Masukkan SSID"><label for="pass">Password Wi-Fi</label><div class="password-wrap"><input id="pass" type="password" placeholder="Password jaringan" autocomplete="new-password"><button class="btn password-toggle" id="wifiPassToggle" type="button" onclick="toggleWifiPassword()" aria-label="Tampilkan password" aria-pressed="false">Lihat</button></div><div class="btnrow"><button class="btn" onclick="saveWifi()">Simpan Wi-Fi</button><button class="btn primary" onclick="connectWifi()">Hubungkan</button></div><div id="wifiStatus" class="muted">Status koneksi belum dibaca.</div></div><div class="notice">Access Point perangkat tetap tersedia melalui N2 IOT · 192.168.4.1.</div></section>
<section class="page" id="page-monitor"><div class="pagehead"><h2>Monitoring</h2><p>Pusat kesehatan perangkat dan riwayat aktivitas N2.</p></div><div class="panel"><h3>Device Health Center</h3><p class="muted">Pemantauan kondisi ESP32 secara lokal. Data diperbarui setiap 5 detik.</p><div id="healthStatus" class="notice">Mengambil data kesehatan perangkat...</div><div class="formgrid" style="margin-top:10px"><div class="schedule"><div class="muted">Uptime</div><strong id="hUptime">--</strong></div><div class="schedule"><div class="muted">Wi-Fi RSSI</div><strong id="hRssi">--</strong></div><div class="schedule"><div class="muted">Free Heap</div><strong id="hHeap">--</strong></div><div class="schedule"><div class="muted">Minimum Heap</div><strong id="hMinHeap">--</strong></div><div class="schedule"><div class="muted">CPU</div><strong id="hCpu">--</strong></div><div class="schedule"><div class="muted">AP Clients</div><strong id="hAp">--</strong></div></div><div class="divider"></div><div class="schedinfo" id="hDetails">Detail perangkat belum tersedia.</div><div class="divider"></div><strong style="font-size:13px">Status relay dan otomatisasi</strong><div id="hRelays" class="schedinfo">Memuat...</div><div class="divider"></div><div class="muted" id="hUpdated">Belum diperbarui.</div></div><div class="panel"><div class="schedulehead"><div><h3 style="margin:0">Activity Log</h3><div class="muted">Riwayat kejadian perangkat tersimpan di ESP32 (maksimal 24 kejadian).</div></div><button class="btn" onclick="refreshActivity()">↻ Muat ulang</button></div><div class="btnrow"><button class="btn danger" onclick="clearActivity()">Bersihkan riwayat</button></div><div id="activityStatus" class="muted" style="margin-top:10px">Memuat riwayat aktivitas...</div><div id="activityList" style="margin-top:10px"><div class="empty">Belum ada aktivitas.</div></div></div></section>
<section class="page" id="page-system"><div class="pagehead"><h2>Pengaturan sistem</h2><p>Konfigurasi Blynk dan pemeliharaan perangkat.</p></div><div class="panel"><h3>Nama Channel Relay</h3><p class="muted">Ubah nama 4 channel sesuai perangkat. Nama tersimpan di ESP32 dan langsung tampil di dashboard, timer, serta jadwal.</p><div id="channelNames"></div></div><div class="panel"><h3>Blynk IoT</h3><p class="muted">Template Novia Home ditetapkan di firmware. Masukkan Auth Token perangkat.</p><label for="token">Auth Token</label><input id="token" type="password" placeholder="Masukkan Auth Token Blynk"><div class="btnrow"><button class="btn" onclick="saveBlynk()">Simpan Auth Token</button><button class="btn primary" onclick="connectBlynk()">Hubungkan Blynk</button></div><div id="blynkStatus" class="muted">Status Blynk belum dibaca.</div></div><div class="panel"><h3>Mapping Virtual Pin Relay</h3><p class="muted">Atur datastream relay yang dipakai firmware. Samakan persis dengan Virtual Pin CH1–CH4 di aplikasi Novia Home. V4–V23 juga dipakai timer/jadwal N2. Jika salah satu pin rentang ini dipakai relay, APK otomatis menonaktifkan panel otomatisasi untuk perangkat tersebut.</p><div class="formgrid"><div><label for="rvpin0">CH1 · Virtual Pin</label><input id="rvpin0" inputmode="numeric" maxlength="3" placeholder="0"></div><div><label for="rvpin1">CH2 · Virtual Pin</label><input id="rvpin1" inputmode="numeric" maxlength="3" placeholder="1"></div><div><label for="rvpin2">CH3 · Virtual Pin</label><input id="rvpin2" inputmode="numeric" maxlength="3" placeholder="2"></div><div><label for="rvpin3">CH4 · Virtual Pin</label><input id="rvpin3" inputmode="numeric" maxlength="3" placeholder="3"></div></div><div class="btnrow"><button class="btn" onclick="loadBlynkMapping()">Muat mapping</button><button class="btn primary" onclick="saveBlynkMapping()">Simpan mapping</button></div><div id="mappingStatus" class="muted">Mapping firmware belum dibaca.</div><div class="notice">Mapping disimpan di ESP32. Firmware dan APK harus memakai nomor pin yang sama. Mapping ini tidak otomatis dikirim ke database konfigurasi APK.</div></div><div class="panel"><h3>Backup &amp; Restore</h3><p class="muted">Simpan atau pulihkan konfigurasi N2 melalui file JSON. Backup mencakup Wi-Fi, token Blynk, mapping Virtual Pin relay, nama relay, jadwal, dan checkpoint timer. Status relay aktif tidak ikut dipulihkan demi keamanan.</p><div class="notice">PENTING: file backup berisi password Wi-Fi dan token Blynk dalam bentuk teks biasa. Simpan di tempat pribadi dan jangan membagikannya.</div><div class="btnrow"><button class="btn primary" onclick="downloadBackup()">⬇ Backup konfigurasi</button><button class="btn" onclick="document.getElementById('restoreFile').click()">⬆ Pilih file restore</button></div><input id="restoreFile" type="file" accept="application/json,.json" style="display:none" onchange="restoreBackup(this)"><div id="backupStatus" class="muted" style="margin-top:10px">Backup hanya berisi konfigurasi; riwayat aktivitas dan status relay tidak disertakan.</div></div><div class="panel"><h3>Tampilan</h3><p class="muted">Pilih tema dashboard sesuai kenyamanan.</p><div class="btnrow"><button class="btn" onclick="setTheme('light')">☀ Light</button><button class="btn" onclick="setTheme('dark')">☾ Dark</button></div></div><div class="panel"><h3>Pemeliharaan</h3><p class="muted">Restart perangkat atau hapus seluruh konfigurasi tersimpan.</p><div class="btnrow"><button class="btn" onclick="restart()">Restart ESP32</button><button class="btn danger" onclick="resetAll()">Reset semua setting</button></div></div><div class="panel"><h3>Informasi perangkat</h3><div class="muted">N2 IOT · ESP32 Dev Kit V1<br>Relay 4 channel · Active HIGH<br>Zona waktu: WIB (UTC+7)</div></div></section>
</div><nav class="nav"><div class="navinner"><button class="navbtn active" data-page="home" onclick="showPage('home',this)"><span class="ico">⌂</span><small>Home</small></button><button class="navbtn" data-page="timer" onclick="showPage('timer',this)"><span class="ico">◷</span><small>Timer</small></button><button class="navbtn" data-page="schedule" onclick="showPage('schedule',this)"><span class="ico">▦</span><small>Jadwal</small></button><button class="navbtn" data-page="wifi" onclick="showPage('wifi',this)"><span class="ico">⌁</span><small>Wi-Fi</small></button><button class="navbtn" data-page="monitor" onclick="showPage('monitor',this)"><span class="ico">◉</span><small>Monitor</small></button><button class="navbtn" data-page="system" onclick="showPage('system',this)"><span class="ico">⚙</span><small>Sistem</small></button></div></nav>
<script>
const $=id=>document.getElementById(id);let latest=null;
async function api(u,o){const r=await fetch(u,o);let d=await r.json();if(!r.ok)throw new Error(d.error||'Permintaan gagal');return d}
function setTheme(t){document.documentElement.dataset.theme=t;localStorage.setItem('n2iot-theme',t);$('themeBtn').textContent=t==='dark'?'☀':'☾'}function toggleTheme(){setTheme(document.documentElement.dataset.theme==='dark'?'light':'dark')}setTheme(localStorage.getItem('n2iot-theme')||'dark');
function toggleWifiPassword(){const field=$('pass'),button=$('wifiPassToggle');const show=field.type==='password';field.type=show?'text':'password';button.textContent=show?'Sembunyi':'Lihat';button.setAttribute('aria-label',show?'Sembunyikan password':'Tampilkan password');button.setAttribute('aria-pressed',show?'true':'false')}
function showPage(p,btn){document.querySelectorAll('.page').forEach(x=>x.classList.toggle('active',x.id==='page-'+p));document.querySelectorAll('.navbtn').forEach(x=>x.classList.toggle('active',x.dataset.page===p));window.scrollTo({top:0,behavior:'smooth'})}
function fmt(ms){let s=Math.ceil(ms/1000),h=Math.floor(s/3600),m=Math.floor((s%3600)/60),r=s%60;return h>0?[h,m,r].map(x=>String(x).padStart(2,'0')).join(':'):[m,r].map(x=>String(x).padStart(2,'0')).join(':')}
function timeText(m){return String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0')}
function esc(v){return String(v).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('\"','&quot;').replaceAll("'",'&#39;')}
function channelName(i){return latest?.channels?.[i]?.name||('Relay '+(i+1))}
function renderChannelNames(){if(!latest)return;const timerChannel=$('tc').value;if(!$('channelNames').children.length)$('channelNames').innerHTML=latest.channels.map((c,i)=>`<label for="chname${i}">Channel ${i+1}</label><input id="chname${i}" maxlength="20" value="${esc(c.name)}" placeholder="Nama relay"><div class="btnrow"><button class="btn primary" onclick="saveChannelName(${i})">Simpan nama</button></div>`).join('');latest.channels.forEach((c,i)=>{let el=$('chname'+i);if(document.activeElement!==el)el.value=c.name});$('tc').innerHTML=latest.channels.map((c,i)=>`<option value="${i}">${esc(c.name)}</option>`).join('');$('tc').value=timerChannel}
function scheduleCard(i){return `<article class="schedule"><div class="schedulehead"><strong id="schedname${i}">Relay ${i+1} · Jadwal Mandiri</strong><span class="state" id="sbadge${i}">Memuat</span></div><label><input id="sen${i}" type="checkbox"> Aktifkan jadwal channel ini</label><div class="formgrid"><div><label for="son${i}">Waktu ON</label><input id="son${i}" type="time" value="07:00"></div><div><label for="sof${i}">Waktu OFF</label><input id="sof${i}" type="time" value="22:00"></div></div><div class="schedinfo" id="sinfo${i}">Memuat informasi jadwal...</div><div class="btnrow"><button class="btn primary" onclick="saveSchedule(${i})">Simpan Jadwal CH${i+1}</button></div></article>`}
$('schedules').innerHTML=[0,1,2,3].map(scheduleCard).join('');
async function refresh(){try{let d=await api('/api/state');latest=d;$('wifiStatus').textContent='Wi-Fi: '+d.wifi.state+' · '+(d.wifi.connected?(d.wifi.ssid+' · '+d.wifi.ip):'AP lokal tetap aktif');$('blynkStatus').textContent='Blynk: '+d.blynk.state;let onCount=d.channels.filter(c=>c.relay).length;$('relays').innerHTML=d.channels.map((c,i)=>{let timer=c.timerActive?(c.timerPaused?'Timer ditahan · '+fmt(c.remainingMs):`Timer aktif · ${fmt(c.remainingMs)}`):'Timer nonaktif';let sched=c.scheduleActive?'Jadwal aktif':'Jadwal nonaktif';return `<article class="relay"><div class="relaytop"><span class="relayname">${esc(c.name)}</span><span class="state ${c.relay?'on':''}">${c.relay?'ON':'OFF'}</span></div><div class="relaybottom"><div class="relaymeta">${timer}<br>${sched}</div><button class="switch ${c.relay?'':'off'}" onclick="toggle(${i},${!c.relay})">${c.relay?'Matikan':'Nyalakan'}</button></div></article>`}).join('');$('summary').textContent=`${onCount} dari 4 relay sedang ON · ${d.channels.filter(c=>c.timerActive).length} timer aktif · ${d.channels.filter(c=>c.scheduleActive).length} jadwal aktif`;
$('timerStatus').innerHTML=d.channels.map((c,i)=>`<div class="schedule"><div class="schedulehead"><strong>${esc(c.name)}</strong><span class="state ${c.timerActive&&!c.timerPaused?'on':''}">${c.timerPaused?'TIMER DITAHAN':(c.timerActive?'TIMER AKTIF':'TIDAK AKTIF')}</span></div><div class="schedinfo">${c.timerActive?'Sisa waktu: <b>'+fmt(c.remainingMs)+'</b>':'Tidak ada timer berjalan'}<br>Relay: ${c.relay?'ON':'OFF'}</div></div>`).join('');
renderChannelNames();d.channels.forEach((c,i)=>{$('schedname'+i).textContent=c.name+' · Jadwal Mandiri';let en=$('sen'+i),on=$('son'+i),off=$('sof'+i);if(document.activeElement!==en)en.checked=c.scheduleActive;if(document.activeElement!==on)on.value=timeText(c.scheduleOn);if(document.activeElement!==off)off.value=timeText(c.scheduleOff);let badge=$('sbadge'+i),info=$('sinfo'+i);badge.textContent=c.scheduleActive?'AKTIF':'NONAKTIF';badge.className='state '+(c.scheduleActive?'on':'');if(!c.scheduleActive)info.innerHTML='<span class="bad">Jadwal nonaktif.</span> Relay tidak dikendalikan oleh jadwal.';else if(!c.clockValid)info.innerHTML='<span class="bad">Menunggu sinkronisasi waktu NTP.</span>';else{let phase=c.windowActive?'Periode ON sedang berjalan':'Di luar periode ON';let next=c.minutesToChange>0?`<br>Pergantian berikutnya: <b>${c.nextOn?'ON':'OFF'}</b> dalam ${c.minutesToChange} menit`:'<br>Jam ON dan OFF sama; tidak ada pergantian.';info.innerHTML=`<span class="good">Jadwal aktif</span><br>Waktu ON: <b>${timeText(c.scheduleOn)}</b> · Waktu OFF: <b>${timeText(c.scheduleOff)}</b><br>Fase jadwal: ${phase}${next}<br>Status relay saat ini: <b>${c.relay?'ON':'OFF'}</b>`}});$('clock').textContent=d.time.localTime||'Waktu belum valid';$('timeStatus').textContent=d.time.status;$('timeStatus').className='state '+(d.time.valid?'on':'');
}catch(e){$('summary').textContent='Gagal membaca status perangkat: '+e.message}}
async function saveChannelName(ch){let name=$('chname'+ch).value.trim();if(!name){alert('Nama channel tidak boleh kosong');return}try{await api('/api/channelname?ch='+ch+'&name='+encodeURIComponent(name),{method:'POST'});await refresh();alert('Nama channel berhasil disimpan')}catch(e){alert('Gagal menyimpan nama: '+e.message)}}
async function toggle(c,s){try{await api(`/api/relay?ch=${c}&state=${s?1:0}`,{method:'POST'});refresh()}catch(e){alert(e.message)}}
async function scan(){$('nets').textContent='Memindai jaringan...';try{let a;for(let i=0;i<18;i++){a=await api('/api/scan');if(a.busy){$('nets').textContent='Scan tidak dijalankan: putuskan koneksi router atau tunggu proses koneksi selesai agar koneksi aktif tidak terganggu.';return}if(!a.scanning)break;await new Promise(r=>setTimeout(r,500))}$('nets').innerHTML=(a.networks||[]).length?a.networks.map(n=>`<button class="btn" style="margin:4px" data-ssid="${String(n.ssid).replaceAll('&','&amp;').replaceAll('"','&quot;').replaceAll('<','&lt;')}" onclick="$('ssid').value=this.dataset.ssid">${String(n.ssid).replaceAll('<','&lt;')} · ${n.rssi} dBm</button>`).join(''):'Tidak ditemukan jaringan.'}catch(e){$('nets').textContent='Scan gagal: '+e.message}}
async function saveWifi(){try{await api('/api/wifi',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body:new URLSearchParams({ssid:$('ssid').value,pass:$('pass').value})});$('pass').value='';alert('Wi-Fi hanya disimpan. ESP32 belum mencoba terhubung. Tekan Hubungkan jika siap.')}catch(e){alert(e.message)}}
async function connectWifi(){try{await api('/api/wifi/connect',{method:'POST'});$('wifiStatus').textContent='Percobaan koneksi dimulai satu kali...';}catch(e){alert(e.message)}}
async function saveBlynk(){if(!$('token').value.trim()){alert('Auth Token belum diisi');return}try{await api('/api/blynk',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body:new URLSearchParams({token:$('token').value.trim()})});$('token').value='';alert('Auth Token hanya disimpan. ESP32 belum mencoba login. Tekan Hubungkan Blynk jika siap.')}catch(e){alert(e.message)}}
async function loadBlynkMapping(){try{const d=await api('/api/blynk/mapping');d.pins.forEach((pin,i)=>$('rvpin'+i).value=String(pin));$('mappingStatus').textContent='Mapping aktif: '+d.pins.map((p,i)=>'CH'+(i+1)+'=V'+p).join(' · ')}catch(e){$('mappingStatus').textContent='Gagal membaca mapping: '+e.message}}
async function saveBlynkMapping(){const pins=[0,1,2,3].map(i=>$('rvpin'+i).value.trim());if(pins.some(v=>!/^\d{1,3}$/.test(v))){alert('Isi setiap Virtual Pin dengan angka 0–255.');return}const nums=pins.map(Number);if(nums.some(v=>v<0||v>255)||new Set(nums).size!==4){alert('Pin harus unik dan berada pada rentang V0–V255.');return}try{const d=await api('/api/blynk/mapping',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body:new URLSearchParams({pins:pins.join(',')})});$('mappingStatus').textContent='Tersimpan: '+d.pins.map((p,i)=>'CH'+(i+1)+'=V'+p).join(' · ');alert('Mapping relay berhasil disimpan di ESP32. Samakan pin ini di konfigurasi Novia Home.')}catch(e){alert('Gagal menyimpan mapping: '+e.message)}}
async function connectBlynk(){try{await api('/api/blynk/connect',{method:'POST'});$('blynkStatus').textContent='Percobaan koneksi Blynk dimulai satu kali...';}catch(e){alert(e.message)}}
async function timer(){let minutes=Math.max(1,Math.min(10080,parseInt($('td').value||'1',10)));try{await api(`/api/timer?ch=${$('tc').value}&target=${$('tt').value}&minutes=${minutes}`,{method:'POST'});refresh();alert('Timer aktif: '+minutes+' menit')}catch(e){alert(e.message)}}
async function cancelTimer(){try{await api('/api/timercancel?ch='+$('tc').value,{method:'POST'});refresh();alert('Timer dibatalkan.')}catch(e){alert(e.message)}}
async function saveSchedule(ch){let a=$('son'+ch).value.split(':').map(Number),b=$('sof'+ch).value.split(':').map(Number),en=$('sen'+ch).checked;try{await api(`/api/schedule?ch=${ch}&en=${en?1:0}&on=${a[0]*60+a[1]}&off=${b[0]*60+b[1]}`,{method:'POST'});alert('Jadwal CH'+(ch+1)+' berhasil disimpan');refresh()}catch(e){alert('Gagal menyimpan jadwal: '+e.message)}}
async function restart(){if(!confirm('Restart ESP32 sekarang?'))return;try{await api('/api/restart',{method:'POST'});alert('ESP32 sedang restart.')}catch(e){}}
async function resetAll(){if(confirm('Hapus semua konfigurasi dan restart?')){try{await api('/api/reset',{method:'POST'})}catch(e){}}}
function bytesText(v){return (Number(v||0)/1024).toFixed(1)+' KB'}
function uptimeText(v){let s=Number(v||0),d=Math.floor(s/86400);s%=86400;let h=Math.floor(s/3600);s%=3600;let m=Math.floor(s/60);s%=60;return (d?d+'h ':'')+String(h).padStart(2,'0')+':'+String(m).padStart(2,'0')+':'+String(s).padStart(2,'0')}
async function refreshHealth(){try{let h=await api('/api/health');$('healthStatus').textContent='Perangkat aktif · '+(h.wifiConnected?'Wi-Fi terhubung':'Wi-Fi offline')+' · Blynk '+(h.blynkConnected?'terhubung':'tidak terhubung')+' · Waktu '+h.time.status;$('hUptime').textContent=uptimeText(h.uptimeSeconds);$('hRssi').textContent=h.wifiConnected?h.rssiDbm+' dBm':'Offline';$('hHeap').textContent=bytesText(h.freeHeap);$('hMinHeap').textContent=bytesText(h.minFreeHeap);$('hCpu').textContent=h.cpuMHz+' MHz';$('hAp').textContent=h.apStations+' perangkat';$('hDetails').innerHTML='Chip: <b>'+esc(h.chipModel)+'</b> · Revisi: <b>'+h.chipRevision+'</b><br>Reset terakhir: <b>'+esc(h.resetReason)+'</b><br>Ukuran firmware: <b>'+bytesText(h.sketchSize)+'</b> · Ruang OTA: <b>'+bytesText(h.freeSketchSpace)+'</b><br>PSRAM: <b>'+bytesText(h.psramSize)+'</b><br>Waktu ESP32: <b>'+esc(h.time.localTime||'Belum valid')+'</b> · Status: <b>'+esc(h.time.status)+'</b>';$('hRelays').innerHTML=h.relays.map(r=>'<div style="padding:5px 0;border-bottom:1px solid var(--line)"><b>CH'+(r.channel+1)+'</b> · '+(r.relay?'ON':'OFF')+' · Timer: '+(r.timerActive?(r.timerPaused?'DITAHAN':'AKTIF'):'OFF')+' · Jadwal: '+(r.scheduleActive?'AKTIF':'OFF')+(r.timerActive?' · Sisa '+fmt(r.remainingMs):'')+'</div>').join('');$('hUpdated').textContent='Pembaruan terakhir: '+new Date().toLocaleTimeString('id-ID')}catch(e){$('healthStatus').textContent='Gagal membaca Device Health: '+e.message}}
function activityIcon(category){return ({RELAY:'⚡',TIMER:'◷',JADWAL:'▦',NETWORK:'⌁',BLYNK:'☁',TIME:'◷',SYSTEM:'⚙'})[category]||'•'}
function activityTime(e){if(e.epoch>0)return new Date(e.epoch*1000).toLocaleString('id-ID');return 'Uptime '+uptimeText(e.uptimeSeconds)}
async function refreshActivity(){try{let d=await api('/api/events');$('activityStatus').textContent=d.count+' kejadian tersimpan · maksimal 24';$('activityList').innerHTML=d.events.length?d.events.map(e=>`<div class="schedule" style="display:flex;gap:11px;align-items:flex-start"><div style="font-size:20px">${activityIcon(e.category)}</div><div style="min-width:0;flex:1"><div class="schedulehead"><strong>${esc(e.category)}</strong><span class="muted">${esc(activityTime(e))}</span></div><div class="schedinfo" style="margin-top:4px">${esc(e.message)}</div></div></div>`).join(''):'<div class="empty">Belum ada aktivitas yang tercatat.</div>'}catch(e){$('activityStatus').textContent='Gagal membaca riwayat: '+e.message}}
async function clearActivity(){if(!confirm('Bersihkan riwayat aktivitas? Konfigurasi perangkat tidak akan terhapus.'))return;try{await api('/api/events/clear',{method:'POST'});await refreshActivity()}catch(e){alert('Gagal membersihkan riwayat: '+e.message)}}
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
   status.textContent='Backup berhasil disimpan ke lokasi yang kamu pilih: '+(handle.name||filename);
  }else{
   const url=URL.createObjectURL(blob),a=document.createElement('a');a.href=url;a.download=filename;a.style.display='none';document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),30000);
   status.textContent='File backup berhasil dibuat. Browser menyimpannya ke folder Download/Unduhan atau lokasi unduhan yang sudah diatur di browser. Untuk memilih folder, aktifkan opsi “Tanyakan lokasi penyimpanan” pada pengaturan unduhan browser jika tersedia.';
  }
 }catch(e){if(e.name==='AbortError'){status.textContent='Penyimpanan backup dibatalkan. Tidak ada konfigurasi yang diubah.';return}status.textContent='Backup gagal: '+e.message;alert('Backup gagal: '+e.message)}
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
  alert('Restore berhasil. ESP32 akan restart. Hubungkan kembali dashboard setelah perangkat aktif.');
 }catch(e){status.textContent='Restore gagal: '+e.message;alert('Restore gagal: '+e.message)}
 finally{input.value=''}
}
setInterval(refresh,1000);setInterval(refreshHealth,5000);setInterval(refreshActivity,7000);refresh();refreshHealth();refreshActivity();loadBlynkMapping();
</script></body></html>)HTML";}
static void sendJson(const String& s){server.send(200,"application/json",s);}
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
  String j = "{\"schemaVersion\":1,\"uptimeSeconds\":";
  j += String((uint32_t)(millis() / 1000UL));
  j += ",\"chipModel\":\"" + String(ESP.getChipModel()) + "\"";
  j += ",\"chipRevision\":" + String(ESP.getChipRevision());
  j += ",\"cpuMHz\":" + String(ESP.getCpuFreqMHz());
  j += ",\"freeHeap\":" + String(ESP.getFreeHeap());
  j += ",\"minFreeHeap\":" + String(ESP.getMinFreeHeap());
  j += ",\"heapSize\":" + String(ESP.getHeapSize());
  j += ",\"psramSize\":" + String(ESP.getPsramSize());
  j += ",\"sketchSize\":" + String(ESP.getSketchSize());
  j += ",\"freeSketchSpace\":" + String(ESP.getFreeSketchSpace());
  const bool wifiUp = wifiManager.connected();
  j += ",\"wifiConnected\":" + String(wifiUp ? "true" : "false");
  j += ",\"rssiDbm\":" + String(wifiUp ? WiFi.RSSI() : 0);
  j += ",\"apStations\":" + String(WiFi.softAPgetStationNum());
  j += ",\"blynkConnected\":" + String(blynkManager.connected() ? "true" : "false");
  j += ",\"resetReason\":\"" + String(resetReasonName(esp_reset_reason())) + "\"";
  j += ",\"time\":" + timeManager.statusJson();
  j += ",\"relays\":[";
  for (uint8_t i = 0; i < RELAY_COUNT; ++i) {
    if (i) j += ",";
    uint32_t remaining = 0;
    const bool timerActive = timerSchedule.getTimerStatus(i, remaining);
    const bool scheduleActive = timerSchedule.getScheduleStatus(i);
    j += "{\"channel\":" + String(i);
    j += ",\"relay\":" + String(relay.getRelay(i) ? "true" : "false");
    j += ",\"timerActive\":" + String(timerActive ? "true" : "false");
    j += ",\"timerPaused\":" + String(timerSchedule.isTimerPaused(i) ? "true" : "false");
    j += ",\"remainingMs\":" + String(remaining);
    j += ",\"scheduleActive\":" + String(scheduleActive ? "true" : "false") + "}";
  }
  j += "]}";
  return j;
}
void WebDashboard::begin(){ server.on("/",HTTP_GET,[]{server.send(200,"text/html",page());});
 server.on("/api/state",HTTP_GET,[]{String s="{\"channels\":[";for(int i=0;i<4;i++){if(i)s+=",";uint32_t remaining=0;bool timerActive=timerSchedule.getTimerStatus(i,remaining);ChannelSchedule sc;bool window=false,nextOn=false;uint16_t until=0;bool clockValid=timerSchedule.getScheduleInfo(i,sc,window,until,nextOn);String name=storage.getString((String("chname")+i).c_str(),String("Relay ")+String(i+1));name.replace("\\", "\\\\");name.replace("\"", "\\\"");s+="{\"name\":\""+name+"\",\"blynkVpin\":"+String(storage.getRelayVPin((uint8_t)i))+",\"relay\":";s+=relay.getRelay(i)?"true":"false";s+=",\"timerActive\":";s+=timerActive?"true":"false";s+=",\"timerPaused\":";s+=timerSchedule.isTimerPaused((uint8_t)i)?"true":"false";s+=",\"remainingMs\":"+String(remaining);s+=",\"scheduleActive\":";s+=sc.enabled?"true":"false";s+=",\"scheduleOn\":"+String(sc.onMinute);s+=",\"scheduleOff\":"+String(sc.offMinute);s+=",\"windowActive\":";s+=window?"true":"false";s+=",\"minutesToChange\":"+String(until);s+=",\"nextOn\":";s+=nextOn?"true":"false";s+=",\"clockValid\":";s+=clockValid?"true":"false";s+="}";}s+="],\"time\":"+timeManager.statusJson()+",\"wifi\":"+wifiManager.statusJson()+",\"blynk\":"+blynkManager.statusJson()+"}";sendJson(s);});
 server.on("/api/health",HTTP_GET,[]{sendJson(healthJson());});
 server.on("/api/events",HTTP_GET,[]{sendJson(activityLog.toJson());});
 server.on("/api/events/clear",HTTP_POST,[]{activityLog.clear();sendJson("{\"ok\":true}");});
 server.on("/api/backup",HTTP_GET,[]{
   StaticJsonDocument<4096> doc;
   doc["product"]="N2-IOT"; doc["schemaVersion"]=1; doc["createdAtUptimeMs"]=(uint32_t)millis();
   JsonObject wifi=doc.createNestedObject("wifi"); wifi["ssid"]=storage.getString("wifi_ssid"); wifi["password"]=storage.getString("wifi_pass");
   doc["blynkToken"]=storage.getString("blynk_token");
   JsonArray channels=doc.createNestedArray("channels");
   for(uint8_t i=0;i<4;i++){JsonObject c=channels.createNestedObject();c["name"]=storage.getString((String("chname")+i).c_str(),String("Relay ")+String(i+1));c["blynkVpin"]=storage.getRelayVPin(i);ChannelSchedule sc=storage.getSchedule(i);JsonObject sch=c.createNestedObject("schedule");sch["enabled"]=sc.enabled;sch["onMinute"]=sc.onMinute;sch["offMinute"]=sc.offMinute;ChannelTimer t=storage.getTimer(i);uint32_t currentRemaining=0;bool currentActive=timerSchedule.getTimerStatus(i,currentRemaining);JsonObject tim=c.createNestedObject("timer");tim["active"]=currentActive;tim["target"]=t.target;tim["remainingMs"]=currentActive?currentRemaining:0;}
   String out; serializeJson(doc,out); server.sendHeader("Cache-Control","no-store, no-cache, must-revalidate, max-age=0"); server.sendHeader("Pragma","no-cache"); server.sendHeader("Content-Disposition","attachment; filename=\"N2-IOT-backup.json\""); server.send(200,"application/json",out);
 });
 server.on("/api/restore",HTTP_POST,[]{
   if(!server.hasArg("plain")){server.send(400,"application/json","{\"ok\":false,\"error\":\"file JSON kosong\"}");return;}
   StaticJsonDocument<4096> doc; DeserializationError err=deserializeJson(doc,server.arg("plain"));
   if(err || doc["product"]!="N2-IOT" || doc["schemaVersion"]!=1){server.send(400,"application/json","{\"ok\":false,\"error\":\"format backup tidak valid atau versi tidak didukung\"}");return;}
   JsonObject wifi=doc["wifi"]; JsonArray channels=doc["channels"];
   if(!doc["wifi"].is<JsonObject>() ||
   !wifi["ssid"].is<const char*>() ||
   !wifi["password"].is<const char*>() ||
   !doc["blynkToken"].is<const char*>() ||
   channels.size()!=4){server.send(400,"application/json","{\"ok\":false,\"error\":\"struktur konfigurasi tidak lengkap\"}");return;}
   String ssid=wifi["ssid"].as<String>(), pass=wifi["password"].as<String>(), token=doc["blynkToken"].as<String>();
   if(ssid.length()>32 || pass.length()>64 || token.length()>256){server.send(400,"application/json","{\"ok\":false,\"error\":\"panjang kredensial tidak valid\"}");return;}
   for(uint8_t i=0; i<4; i++) {
    JsonObject c = channels[i];
    JsonObject sc = c["schedule"];
    JsonObject tm = c["timer"];

    if(!channels[i].is<JsonObject>() ||
       !c["name"].is<const char*>() ||
       !c["schedule"].is<JsonObject>() ||
       !c["timer"].is<JsonObject>() ||
       !sc["enabled"].is<bool>() ||
       !sc["onMinute"].is<uint16_t>() ||
       !sc["offMinute"].is<uint16_t>() ||
       !tm["active"].is<bool>() ||
       !tm["target"].is<bool>() ||
       !tm["remainingMs"].is<uint32_t>() ||
       c["name"].as<String>().length()>20 ||
       sc["onMinute"].as<int>()>=1440 ||
       sc["offMinute"].as<int>()>=1440 ||
       tm["remainingMs"].as<uint32_t>()>604800000UL) {

        server.send(
            400,
            "application/json",
            "{\"ok\":false,\"error\":\"data channel atau timer tidak valid\"}"
        );
        return;
    }
}
   uint8_t restoredPins[4];
   for(uint8_t i=0;i<4;i++) {
     JsonObject c = channels[i];
     const int pin = c.containsKey("blynkVpin") ? c["blynkVpin"].as<int>() : i;
     if(pin<0 || pin>255) { server.send(400,"application/json","{\"ok\":false,\"error\":\"mapping Virtual Pin backup tidak valid\"}"); return; }
     for(uint8_t j=0;j<i;j++) if(restoredPins[j]==pin) { server.send(400,"application/json","{\"ok\":false,\"error\":\"mapping Virtual Pin backup duplikat\"}"); return; }
     restoredPins[i]=(uint8_t)pin;
   }
   // Semua validasi selesai sebelum menulis NVS: konfigurasi lama tetap utuh bila file tidak valid.
   storage.putString("wifi_ssid",ssid);storage.putString("wifi_pass",pass);storage.putString("blynk_token",token);storage.putBool("blynk_validated",false);blynkManager.invalidateSavedToken();
   for(uint8_t i=0;i<4;i++){JsonObject c=channels[i];String name=c["name"].as<String>();storage.putString((String("chname")+i).c_str(),name);storage.setRelayVPin(i,restoredPins[i]);JsonObject sc=c["schedule"];ChannelSchedule schedule;schedule.enabled=sc["enabled"]|false;schedule.onMinute=sc["onMinute"].as<uint16_t>();schedule.offMinute=sc["offMinute"].as<uint16_t>();storage.setSchedule(i,schedule);JsonObject tm=c["timer"];ChannelTimer timer;timer.active=tm["active"]|false;timer.target=tm["target"]|false;timer.remainingMs=tm["remainingMs"].as<uint32_t>();storage.setTimer(i,timer);}
   activityLog.add("SYSTEM","Konfigurasi dipulihkan dari file backup");server.send(200,"application/json","{\"ok\":true,\"restart\":true}");server.client().stop();delay(300);ESP.restart();
 });
 server.on("/api/channelname",HTTP_POST,[](){int ch=server.arg("ch").toInt();String name=server.arg("name");name.trim();if(ch<0||ch>3||!name.length()||name.length()>20){server.send(400,"application/json","{\"ok\":false,\"error\":\"nama tidak valid (1-20 karakter)\"}");return;}name.replace("\"", "");name.replace("\\", "");storage.putString((String("chname")+ch).c_str(),name);sendJson("{\"ok\":true}");});
 server.on("/api/relay",HTTP_POST,[]{int c=server.arg("ch").toInt();String raw=server.arg("state");if(c<0||c>=4||(raw!="0"&&raw!="1")){server.send(400,"application/json","{\"ok\":false,\"error\":\"parameter relay tidak valid\"}");return;}relay.setRelay((uint8_t)c,raw=="1",SRC_WEB);sendJson("{\"ok\":true}");});
 server.on("/api/scan",HTTP_GET,[]{sendJson(wifiManager.scanJson());});
 server.on("/api/wifi",HTTP_POST,[]{storage.putString("wifi_ssid",server.arg("ssid"));storage.putString("wifi_pass",server.arg("pass"));sendJson("{\"ok\":true}");});
 server.on("/api/wifi/connect",HTTP_POST,[]{if(!wifiManager.connectSaved()){server.send(409,"application/json","{\"ok\":false,\"error\":\"Koneksi sedang diproses/scan aktif atau SSID belum tersedia.\"}");return;}sendJson("{\"ok\":true}");});
 server.on("/api/blynk",HTTP_POST,[]{String token=server.arg("token");token.trim();if(!token.length()){server.send(400,"application/json","{\"ok\":false,\"error\":\"token kosong\"}");return;}storage.putString("blynk_token",token);sendJson("{\"ok\":true}");});
 server.on("/api/blynk/mapping",HTTP_GET,[]{String j="{\"pins\":[";for(uint8_t i=0;i<RELAY_COUNT;i++){if(i)j+=",";j+=String(storage.getRelayVPin(i));}j+="]}";sendJson(j);});
 server.on("/api/blynk/mapping",HTTP_POST,[]{
   String raw=server.arg("pins");
   raw.trim();
   uint8_t pins[RELAY_COUNT];
   int start=0;
   for(uint8_t i=0;i<RELAY_COUNT;i++){
     const int comma=raw.indexOf(',',start);
     String part;
     if(i<RELAY_COUNT-1){
       if(comma<0){server.send(400,"application/json","{\"ok\":false,\"error\":\"mapping harus berisi tepat empat pin\"}");return;}
       part=raw.substring(start,comma);
       start=comma+1;
     } else {
       if(comma>=0){server.send(400,"application/json","{\"ok\":false,\"error\":\"mapping harus berisi tepat empat pin\"}");return;}
       part=raw.substring(start);
     }
     part.trim();
     if(part.length()==0||part.length()>3){server.send(400,"application/json","{\"ok\":false,\"error\":\"format mapping harus empat angka 0-255\"}");return;}
     for(size_t k=0;k<part.length();k++){
       if(!isDigit(part[k])){server.send(400,"application/json","{\"ok\":false,\"error\":\"Virtual Pin harus berupa angka\"}");return;}
     }
     const int value=part.toInt();
     if(value>255){server.send(400,"application/json","{\"ok\":false,\"error\":\"Virtual Pin harus berada pada rentang V0-V255\"}");return;}
     pins[i]=(uint8_t)value;
   }
   for(uint8_t i=0;i<RELAY_COUNT;i++){
     for(uint8_t j=0;j<i;j++){
       if(pins[i]==pins[j]){server.send(400,"application/json","{\"ok\":false,\"error\":\"Virtual Pin tidak boleh duplikat\"}");return;}
     }
   }
   for(uint8_t i=0;i<RELAY_COUNT;i++)storage.setRelayVPin(i,pins[i]);
   if(blynkManager.connected())blynkManager.connectedSync();
   activityLog.add("BLYNK","Mapping Virtual Pin relay diperbarui");
   String j="{\"ok\":true,\"pins\":[";
   for(uint8_t i=0;i<RELAY_COUNT;i++){if(i)j+=",";j+=String(pins[i]);}
   j+="]}";
   sendJson(j);
 });
 server.on("/api/blynk/connect",HTTP_POST,[]{if(!blynkManager.connectSaved()){server.send(409,"application/json","{\"ok\":false,\"error\":\"Permintaan koneksi Blynk sedang diproses.\"}");return;}sendJson("{\"ok\":true}");});
 server.on("/api/timer",HTTP_POST,[]{int ch=server.arg("ch").toInt();int target=server.arg("target").toInt();long minutes=server.arg("minutes").toInt();if(ch<0||ch>=4||(target!=0&&target!=1)||minutes<1||minutes>10080){server.send(400,"application/json","{\"ok\":false,\"error\":\"parameter timer tidak valid (durasi 1-10080 menit)\"}");return;}timerSchedule.startTimer((uint8_t)ch,target==1,(uint32_t)minutes*60000UL);sendJson("{\"ok\":true}");});
 server.on("/api/timercancel",HTTP_POST,[]{int ch=server.arg("ch").toInt();if(ch<0||ch>=4){server.send(400,"application/json","{\"ok\":false,\"error\":\"channel tidak valid\"}");return;}activityLog.add("TIMER",String("Timer CH")+String(ch+1)+" dibatalkan melalui dashboard");timerSchedule.cancelTimer((uint8_t)ch);sendJson("{\"ok\":true}");});
 server.on("/api/schedule",HTTP_POST,[]{int ch=server.arg("ch").toInt();int en=server.arg("en").toInt();int on=server.arg("on").toInt();int off=server.arg("off").toInt();if(ch<0||ch>=4||(en!=0&&en!=1)||on<0||on>=1440||off<0||off>=1440){server.send(400,"application/json","{\"ok\":false,\"error\":\"parameter jadwal tidak valid\"}");return;}timerSchedule.setSchedule((uint8_t)ch,en==1,(uint16_t)on,(uint16_t)off);sendJson("{\"ok\":true}");});
 server.on("/api/restart",HTTP_POST,[]{activityLog.add("SYSTEM","Perintah restart dari dashboard");sendJson("{\"ok\":true}");server.client().stop();ESP.restart();});
 server.on("/api/reset",HTTP_POST,[]{activityLog.add("SYSTEM","Reset seluruh konfigurasi diminta dari dashboard");storage.clearAll();sendJson("{\"ok\":true}");server.client().stop();ESP.restart();}); server.begin(); }
void WebDashboard::update(){server.handleClient();}
