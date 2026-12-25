#include "wifi_manager.h"
#include "config.h"
#include "storage.h"
#include "time_manager.h"

WiFiManagerN2 wifiManager;

namespace {
  static const IPAddress N2_AP_IP(192, 168, 4, 1);
  static const IPAddress N2_AP_MASK(255, 255, 255, 0);
  static constexpr uint32_t STA_CONNECT_TIMEOUT_MS = 30000UL;
  static constexpr uint32_t AP_HEALTH_CHECK_MS = 10000UL;
}

void WiFiManagerN2::begin() {
  // ESP32 hanya memiliki satu radio: AP+STA berjalan bersamaan dan berbagi
  // kanal radio. Ketika STA tersambung, kanal AP dapat mengikuti kanal router,
  // tetapi SSID/AP tetap disiarkan dan dashboard lokal tetap tersedia.
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(false); // Retry dikelola non-blocking oleh state machine.
  WiFi.setSleep(false);         // Kurangi latency dan putus-sambung pada STA.

  WiFi.softAPConfig(N2_AP_IP, N2_AP_IP, N2_AP_MASK);
  const bool apStarted = WiFi.softAP(AP_SSID, AP_PASSWORD, 1, false, 4);
  nextApCheckAt = millis() + AP_HEALTH_CHECK_MS;
  Serial.printf("[WIFI] SoftAP %s; SSID=%s IP=%s\n",
                apStarted ? "READY" : "START_FAILED",
                AP_SSID, WiFi.softAPIP().toString().c_str());

  state = "siap_tidak_terhubung";
  String savedSsid = storage.getString("wifi_ssid");
  if (savedSsid.length()) {
    // Percobaan pertama juga masuk kebijakan retry. Password salah tidak
    // membuat perangkat berhenti mencoba selamanya; AP tetap melayani lokal.
    retrySavedCredentials = true;
    reconnectAttemptCount = 0;
    startStaAttempt(savedSsid, storage.getString("wifi_pass"));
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

void WiFiManagerN2::startStaAttempt(const String& ssid, const String& pass) {
  if (!ssid.length()) {
    attemptActive = false;
    state = "ssid_kosong";
    return;
  }

  // Hanya memutus interface STA. Mode AP_STA dan SoftAP tidak dinonaktifkan.
  WiFi.disconnect(false, false);
  activeTargetSsid = ssid;
  connectStartedAt = millis();
  attemptActive = true;
  nextReconnectAt = 0;
  state = "menghubungkan";
  WiFi.begin(ssid.c_str(), pass.c_str());
  Serial.printf("[WIFI] STA attempt started; target SSID=%s; SoftAP mode retained.\n",
                ssid.c_str());
}

bool WiFiManagerN2::connectSaved() {
  if (attemptActive || scanActive) return false;

  const String ssid = storage.getString("wifi_ssid");
  const String pass = storage.getString("wifi_pass");
  if (!ssid.length()) {
    state = "ssid_kosong";
    return false;
  }

  // Tombol Hubungkan selalu menerapkan ulang kredensial tersimpan. Ini juga
  // menangani password yang berubah walau nama SSID tetap sama.
  // Disconnect hanya pada interface STA; SoftAP tetap aktif.
  // Mulai percobaan baru dan aktifkan retry sejak percobaan pertama.
  retrySavedCredentials = true;
  reconnectAttemptCount = 0;
  staWasConnected = false;
  startStaAttempt(ssid, pass);
  return attemptActive;
}

void WiFiManagerN2::scheduleReconnect(const char* reason) {
  if (!retrySavedCredentials) return;
  attemptActive = false;
  const uint32_t delayMs = reconnectDelay();
  nextReconnectAt = millis() + delayMs;
  if (reconnectAttemptCount < 4) ++reconnectAttemptCount;
  state = "router_terputus_mencoba_kembali";
  Serial.printf("[WIFI] %s; retry in %lu ms (attempt=%u)\n",
                reason, (unsigned long)delayMs, reconnectAttemptCount);
}

void WiFiManagerN2::ensureAccessPoint() {
  // Pemulihan hanya dilakukan bila SoftAP benar-benar tidak memiliki alamat.
  // Tidak memanggil softAP berulang saat AP normal agar klien tidak terputus.
  if (WiFi.softAPIP() != IPAddress(0, 0, 0, 0)) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAPConfig(N2_AP_IP, N2_AP_IP, N2_AP_MASK);
  const bool ok = WiFi.softAP(AP_SSID, AP_PASSWORD, 1, false, 4);
  Serial.printf("[WIFI] SoftAP recovery: %s\n", ok ? "OK" : "FAILED");
}

void WiFiManagerN2::update() {
  const uint32_t now = millis();

  if ((int32_t)(now - nextApCheckAt) >= 0) {
    ensureAccessPoint();
    nextApCheckAt = now + AP_HEALTH_CHECK_MS;
  }

  const wl_status_t wifiStatus = WiFi.status();
  if (wifiStatus == WL_CONNECTED) {
    if (!staWasConnected) {
      state = "terhubung";
      timeManager.onNetworkConnected();
      Serial.printf("[WIFI] STA connected; SSID=%s IP=%s; SoftAP IP=%s\n",
                    WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(),
                    WiFi.softAPIP().toString().c_str());
    } else {
      state = "terhubung";
    }
    staWasConnected = true;
    attemptActive = false;
    retrySavedCredentials = true;
    reconnectAttemptCount = 0;
    nextReconnectAt = 0;
    return;
  }

  if (staWasConnected) {
    // STA terputus setelah sebelumnya berhasil.
    staWasConnected = false;
    scheduleReconnect("STA link lost");
  }

  if (attemptActive &&
      (uint32_t)(now - connectStartedAt) >= STA_CONNECT_TIMEOUT_MS) {
    // Batas waktu berlaku untuk percobaan pertama maupun retry. Setelah itu
    // retry terus berjalan dengan exponential backoff, tanpa mematikan AP.
    WiFi.disconnect(false, false);
    scheduleReconnect("STA connection timeout");
  }

  if (retrySavedCredentials && !attemptActive && !scanActive &&
      (int32_t)(now - nextReconnectAt) >= 0) {
    const String ssid = storage.getString("wifi_ssid");
    const String pass = storage.getString("wifi_pass");
    if (ssid.length()) {
      startStaAttempt(ssid, pass);
      state = "menyambungkan_kembali_router";
    } else {
      state = "ssid_kosong";
      nextReconnectAt = now + 60000UL;
    }
  }
}

bool WiFiManagerN2::connected() const {
  return WiFi.status() == WL_CONNECTED;
}

String WiFiManagerN2::statusJson() const {
  String j; j.reserve(260);
  const bool apActive = WiFi.softAPIP() != IPAddress(0, 0, 0, 0);
  j = "{\"state\":\""; j += state; j += "\",\"connected\":";
  j += connected() ? "true" : "false";
  String ssid = WiFi.SSID();
  ssid.replace("\\", "\\\\"); ssid.replace("\"", "\\\"");
  j += ",\"ssid\":\""; j += ssid; j += "\"";
  j += ",\"ip\":\""; j += WiFi.localIP().toString(); j += "\"";
  j += ",\"apActive\":"; j += apActive ? "true" : "false";
  j += ",\"apSsid\":\""; j += AP_SSID; j += "\"";
  j += ",\"apIp\":\""; j += WiFi.softAPIP().toString(); j += "\"";
  j += ",\"apStations\":"; j += String(WiFi.softAPgetStationNum());
  j += "}";
  return j;
}

String WiFiManagerN2::scanJson() {
  // Hindari scan saat STA tersambung/mencoba: pemindaian dapat mengubah kanal
  // radio dan mengganggu AP+STA. Scan tetap asinkron saat STA idle.
  if (attemptActive || WiFi.status() == WL_CONNECTED) {
    return "{\"scanning\":false,\"busy\":true,\"networks\":[]}";
  }

  int n = WiFi.scanComplete();
  if (!scanActive) {
    if (n >= 0) WiFi.scanDelete();
    WiFi.scanNetworks(true, true);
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
