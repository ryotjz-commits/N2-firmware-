#include "wifi_manager.h"
#include "config.h"
#include "storage.h"

WiFiManagerN2 wifiManager;

void WiFiManagerN2::begin() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(false);       // Jangan retry otomatis dengan password salah
  WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1), IPAddress(255,255,255,0));
  WiFi.softAP(AP_SSID, AP_PASSWORD);   // AP tetap hidup apa pun hasil STA
  state = "siap_tidak_terhubung";
  // Tidak memanggil WiFi.begin() di boot. Pengguna harus menekan Hubungkan.
}

void WiFiManagerN2::connectSaved() {
  String ssid = storage.getString("wifi_ssid");
  String pass = storage.getString("wifi_pass");
  if (!ssid.length()) { state = "ssid_kosong"; return; }
  WiFi.disconnect(false, false);
  // Klik Hubungkan adalah percobaan manual baru; kegagalan kredensialnya
  // tidak boleh mewarisi hak auto-reconnect dari koneksi lama.
  everConnected = false;
  nextReconnectAt = 0;
  attemptActive = true;
  connectStartedAt = millis();
  state = "menghubungkan";
  WiFi.begin(ssid.c_str(), pass.c_str()); // Satu percobaan per klik
}

void WiFiManagerN2::update() {
  if (WiFi.status() == WL_CONNECTED) {
    if (state != "terhubung") {
      state = "terhubung";
      configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
    }
    attemptActive = false;
    everConnected = true;             // Hanya setelah pernah berhasil masuk router
    nextReconnectAt = 0;
    return;
  }

  if (attemptActive && (uint32_t)(millis() - connectStartedAt) >= 20000UL) {
    attemptActive = false;
    WiFi.disconnect(false, false);   // Hentikan percobaan STA, AP tidak disentuh
    state = everConnected ? "router_terputus_mencoba_kembali" : "gagal_periksa_password";
    nextReconnectAt = millis() + 15000UL;
  } else if (attemptActive && WiFi.status() == WL_CONNECT_FAILED) {
    attemptActive = false;
    WiFi.disconnect(false, false);
    state = everConnected ? "router_terputus_mencoba_kembali" : "gagal_periksa_password";
    nextReconnectAt = millis() + 15000UL;
  } else if (!attemptActive && state == "terhubung") {
    // WiFi hilang setelah sebelumnya berhasil: aktifkan pemulihan terjadwal.
    state = everConnected ? "router_terputus_mencoba_kembali" : "terputus_tekan_hubungkan";
    nextReconnectAt = millis() + 3000UL;
  }

  // Auto-reconnect hanya diizinkan jika router pernah berhasil terhubung.
  // Salah password pada percobaan pertama tidak akan memicu retry otomatis.
  if (everConnected && !attemptActive && WiFi.status() != WL_CONNECTED &&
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
      nextReconnectAt = millis() + 30000UL;
    }
  }
}

bool WiFiManagerN2::connected() const { return WiFi.status() == WL_CONNECTED; }

String WiFiManagerN2::statusJson() const {
  String j = "{\"state\":\"" + state + "\",\"connected\":";
  j += connected() ? "true" : "false";
  String ssid = WiFi.SSID(); ssid.replace("\\", "\\\\"); ssid.replace("\"", "\\\"");
  j += ",\"ssid\":\"" + ssid + "\",\"ip\":\"" + WiFi.localIP().toString() + "\"}";
  return j;
}

String WiFiManagerN2::scanJson() {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return "{\"scanning\":true,\"networks\":[]}";
  if (!scanActive) {
    WiFi.scanDelete();
    WiFi.scanNetworks(true, true); // Asynchronous scan: jangan blokir loop utama
    scanActive = true;
    return "{\"scanning\":true,\"networks\":[]}";
  }
  n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return "{\"scanning\":true,\"networks\":[]}";
  if (n == WIFI_SCAN_FAILED) {
    scanActive = false;
    return "{\"scanning\":false,\"networks\":[]}";
  }
  String out = "{\"scanning\":false,\"networks\":[";
  for (int i = 0; i < n; ++i) {
    if (i) out += ",";
    String ssid = WiFi.SSID(i);
    ssid.replace("\\", "\\\\"); ssid.replace("\"", "\\\"");
    out += "{\"ssid\":\"" + ssid + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
  }
  out += "]}";
  WiFi.scanDelete(); scanActive = false;
  return out;
}
