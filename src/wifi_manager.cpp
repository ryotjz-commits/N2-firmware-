#include "wifi_manager.h"
#include "config.h"
#include "storage.h"
#include "time_manager.h"

WiFiManagerN2 wifiManager;

void WiFiManagerN2::ensureAP() {
  // AP hanya dibuat ulang jika benar-benar mati. Jangan panggil softAP()
  // berulang kali karena itu memutus klien yang sedang membuka dashboard.
  const wifi_mode_t mode = WiFi.getMode();
  if ((mode & WIFI_AP) == 0 || WiFi.softAPIP() == IPAddress(0, 0, 0, 0)) {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1), IPAddress(255,255,255,0));
    apReady = WiFi.softAP(AP_SSID, AP_PASSWORD, 1, 0, 4);
    if (apReady) Serial.println("[WIFI] AP N2 IOT aktif di 192.168.4.1");
    else Serial.println("[WIFI] PERINGATAN: AP gagal dimulai; akan dicoba ulang.");
  } else {
    apReady = true;
  }
}

void WiFiManagerN2::begin() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);             // Kurangi latency/putus singkat pada AP lokal.
  WiFi.setAutoReconnect(false);     // Retry STA dikelola non-blocking oleh update().
  WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1), IPAddress(255,255,255,0));
  apReady = WiFi.softAP(AP_SSID, AP_PASSWORD, 1, 0, 4);
  state = "siap_tidak_terhubung";
  if (apReady) Serial.println("[WIFI] AP N2 IOT aktif di 192.168.4.1");
  else Serial.println("[WIFI] PERINGATAN: AP gagal dimulai.");

  // Beri waktu AP, HTTP server, dan dashboard siap sebelum STA mulai
  // bergabung ke router. Ini mencegah fase awal AP bertabrakan dengan STA.
  String savedSsid = storage.getString("wifi_ssid");
  if (savedSsid.length()) {
    bootConnectPending = true;
    bootConnectAt = millis() + 4000UL;
    Serial.println("[WIFI] Kredensial tersimpan; koneksi router dijadwalkan setelah AP siap.");
  } else {
    state = "ssid_kosong";
  }
}

uint32_t WiFiManagerN2::reconnectDelay() const {
  // 3, 6, 12, 30, lalu maksimum 60 detik.
  static const uint32_t delays[] = {3000UL, 6000UL, 12000UL, 30000UL, 60000UL};
  const uint8_t index = reconnectAttemptCount < 5 ? reconnectAttemptCount : 4;
  return delays[index];
}

bool WiFiManagerN2::connectSaved(bool force) {
  // Pengiriman manual dari dashboard memiliki prioritas: hentikan percobaan
  // kredensial lama/scan yang masih berjalan sebelum memakai kredensial terbaru.
  if ((attemptActive || scanActive) && !force) return false;
  if (force && (attemptActive || scanActive)) {
    WiFi.disconnect(false, false);
    if (scanActive) WiFi.scanDelete();
    attemptActive = false;
    scanActive = false;
  }
  if (WiFi.status() == WL_CONNECTED && !force) {
    state = "terhubung";
    return true;
  }

  String ssid = storage.getString("wifi_ssid");
  String pass = storage.getString("wifi_pass");
  if (!ssid.length()) { state = "ssid_kosong"; return false; }

  ensureAP();
  WiFi.mode(WIFI_AP_STA);            // Jangan pernah berpindah ke WIFI_STA saja.
  WiFi.disconnect(false, false);    // Putuskan STA saja; SoftAP tetap dipertahankan.
  everConnected = false;
  retrySavedCredentials = false;
  reconnectAttemptCount = 0;
  nextReconnectAt = 0;
  bootConnectPending = false;
  attemptActive = true;
  connectStartedAt = millis();
  state = "menghubungkan";
  Serial.printf("[WIFI] Memulai STA untuk SSID '%s'; AP lokal tetap aktif.\n", ssid.c_str());
  WiFi.begin(ssid.c_str(), pass.c_str());
  return true;
}

void WiFiManagerN2::update() {
  ensureAP();
  if (bootConnectPending && (int32_t)(millis() - bootConnectAt) >= 0 && !attemptActive && !scanActive) {
    bootConnectPending = false;
    connectSaved();
  }
  const wl_status_t wifiStatus = WiFi.status();
  if (wifiStatus == WL_CONNECTED) {
    if (state != "terhubung") {
      state = "terhubung";
      timeManager.onNetworkConnected();
    }
    attemptActive = false;
    everConnected = true;
    retrySavedCredentials = true;
    reconnectAttemptCount = 0;
    nextReconnectAt = 0;
    return;
  }

  // Beri kesempatan penuh hingga timeout; WL_CONNECT_FAILED dapat bersifat
  // sementara pada beberapa versi core/router, jadi tidak langsung dianggap final.
  if (attemptActive && (uint32_t)(millis() - connectStartedAt) >= 20000UL) {
    attemptActive = false;
    WiFi.disconnect(false, false); // AP tetap aktif.
    if (retrySavedCredentials && everConnected) {
      state = "router_terputus_mencoba_kembali";
      nextReconnectAt = millis() + reconnectDelay();
      if (reconnectAttemptCount < 4) ++reconnectAttemptCount;
    } else {
      state = "gagal_periksa_password";
      retrySavedCredentials = false;
      nextReconnectAt = 0;
    }
  } else if (!attemptActive && state == "terhubung") {
    // WiFi hilang setelah sebelumnya berhasil: mulai recovery bertahap.
    state = everConnected ? "router_terputus_mencoba_kembali" : "terputus_tekan_hubungkan";
    reconnectAttemptCount = 0;
    retrySavedCredentials = everConnected;
    nextReconnectAt = everConnected ? millis() + reconnectDelay() : 0;
    if (everConnected && reconnectAttemptCount < 4) ++reconnectAttemptCount;
  }

  // Auto-reconnect hanya untuk jaringan yang pernah berhasil terhubung.
  // Password salah pada koneksi pertama tidak akan memicu retry otomatis.
  if (retrySavedCredentials && !attemptActive && !scanActive &&
      (int32_t)(millis() - nextReconnectAt) >= 0) {
    String ssid = storage.getString("wifi_ssid");
    String pass = storage.getString("wifi_pass");
    if (ssid.length()) {
      WiFi.disconnect(false, false);
      WiFi.begin(ssid.c_str(), pass.c_str());
      connectStartedAt = millis();
      attemptActive = true;
      state = "menyambungkan_kembali_router";
    } else {
      nextReconnectAt = millis() + 60000UL;
    }
  }
}

bool WiFiManagerN2::connected() const { return WiFi.status() == WL_CONNECTED; }

String WiFiManagerN2::statusJson() const {
  String j; j.reserve(180);
  j = "{\"state\":\""; j += state; j += "\",\"connected\":";
  j += connected() ? "true" : "false";
  String ssid = WiFi.SSID(); ssid.replace("\\", "\\\\"); ssid.replace("\"", "\\\"");
  j += ",\"ssid\":\"" + ssid + "\",\"ip\":\"" + WiFi.localIP().toString() + "\"";
  j += ",\"apActive\":"; j += apReady ? "true" : "false";
  j += ",\"apIp\":\"" + WiFi.softAPIP().toString() + "\"";
  j += ",\"apClients\":" + String(WiFi.softAPgetStationNum()) + "}";
  return j;
}

String WiFiManagerN2::scanJson() {
  // Scan STA dapat memindahkan kanal radio dan mengganggu koneksi router.
  // Minta pengguna scan saat STA tidak sedang terhubung/mencoba koneksi.
  if (attemptActive || WiFi.status() == WL_CONNECTED || WiFi.softAPgetStationNum() > 0) {
    return "{\"scanning\":false,\"busy\":true,\"reason\":\"AP sedang dipakai atau STA sedang aktif; masukkan SSID secara manual agar dashboard tidak terputus.\",\"networks\":[]}";
  }

  int n = WiFi.scanComplete();
  if (!scanActive) {
    if (n >= 0) WiFi.scanDelete();
    WiFi.scanNetworks(true, true); // Asynchronous; loop utama tetap berjalan.
    scanActive = true;
    return "{\"scanning\":true,\"networks\":[]}";
  }
  if (n == WIFI_SCAN_RUNNING) return "{\"scanning\":true,\"networks\":[]}";
  if (n == WIFI_SCAN_FAILED) {
    scanActive = false;
    return "{\"scanning\":false,\"networks\":[]}";
  }

  String out; out.reserve(160 + (size_t)n * 96);
  out = "{\"scanning\":false,\"networks\":[";
  for (int i = 0; i < n; ++i) {
    if (i) out += ",";
    String ssid = WiFi.SSID(i);
    ssid.replace("\\", "\\\\"); ssid.replace("\"", "\\\"");
    out += "{\"ssid\":\"" + ssid + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
  }
  out += "]}";
  WiFi.scanDelete();
  scanActive = false;
  return out;
}
