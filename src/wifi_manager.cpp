#include "wifi_manager.h"
#include "config.h"
#include "storage.h"
#include "time_manager.h"

WiFiManagerN2 wifiManager;

void WiFiManagerN2::begin() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(false);       // Jangan retry otomatis dengan password salah
  WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1), IPAddress(255,255,255,0));
  WiFi.softAP(AP_SSID, AP_PASSWORD);   // AP tetap hidup apa pun hasil STA
  state = "siap_tidak_terhubung";
  // Pulihkan kredensial tersimpan setelah AP lokal siap.
  // AP tetap aktif selama STA mencoba tersambung.
  String savedSsid = storage.getString("wifi_ssid");
  if (savedSsid.length()) {
    Serial.println("[WIFI] Kredensial tersimpan ditemukan; memulai koneksi otomatis saat boot.");
    connectSaved();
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

bool WiFiManagerN2::connectSaved() {
  if (attemptActive || scanActive) return false; // Hindari operasi radio tumpang tindih.
  if (WiFi.status() == WL_CONNECTED) {
    state = "terhubung";
    return true;
  }

  String ssid = storage.getString("wifi_ssid");
  String pass = storage.getString("wifi_pass");
  if (!ssid.length()) { state = "ssid_kosong"; return false; }

  WiFi.disconnect(false, false);
  // Klik Hubungkan adalah percobaan manual baru; kegagalan kredensialnya
  // tidak boleh mewarisi hak auto-reconnect dari koneksi lama.
  everConnected = false;
  retrySavedCredentials = false; // Retry otomatis baru diizinkan setelah STA pernah sukses.
  reconnectAttemptCount = 0;
  nextReconnectAt = 0;
  attemptActive = true;
  connectStartedAt = millis();
  state = "menghubungkan";
  WiFi.begin(ssid.c_str(), pass.c_str());
  return true;
}

void WiFiManagerN2::update() {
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
  j += ",\"ssid\":\"" + ssid + "\",\"ip\":\"" + WiFi.localIP().toString() + "\"}";
  return j;
}

String WiFiManagerN2::scanJson() {
  // Jangan scan saat STA sedang terhubung/bernegosiasi: pada ESP32 AP+STA,
  // STA dapat memaksa perpindahan kanal radio dan memutus klien AP.
  if (attemptActive || WiFi.status() == WL_CONNECTED) {
    return "{\"scanning\":false,\"busy\":true,\"reason\":\"sta_busy\",\"networks\":[]}";
  }

  const uint32_t now = millis();
  int n = WiFi.scanComplete();

  if (!scanActive) {
    if ((int32_t)(now - nextScanAllowedAt) < 0) {
      return "{\"scanning\":false,\"busy\":true,\"reason\":\"cooldown\",\"networks\":[]}";
    }

    // Bersihkan hasil scan sebelumnya sebelum memulai scan baru.
    if (n >= 0 || n == WIFI_SCAN_FAILED) WiFi.scanDelete();

    // Passive scan + dwell pendek mengurangi beban radio dan waktu AP
    // berpindah kanal. Async menjaga loop utama tetap melayani relay/web.
    const int16_t scanResult = WiFi.scanNetworks(true, true, true, 60);
    if (scanResult == WIFI_SCAN_FAILED) {
      WiFi.scanDelete();
      nextScanAllowedAt = now + 20000UL;
      return "{\"scanning\":false,\"busy\":false,\"networks\":[]}";
    }
    scanActive = true;
    nextScanAllowedAt = now + 20000UL; // Batasi scan berulang dari tombol/polling.
    return "{\"scanning\":true,\"networks\":[]}";
  }

  if (n == WIFI_SCAN_RUNNING) return "{\"scanning\":true,\"networks\":[]}";
  if (n == WIFI_SCAN_FAILED) {
    WiFi.scanDelete();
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
