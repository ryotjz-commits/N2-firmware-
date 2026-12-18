#include "blynk_manager.h"
#include "config.h"
#include "storage.h"
#include "relay.h"
#include "wifi_manager.h"

#define BLYNK_PRINT Serial
#include <BlynkSimpleEsp32.h>

BlynkManagerN2 blynkManager;

// Terapkan token terbaru dari dashboard. Template ID dan Name berasal dari config.h.
void BlynkManagerN2::applyToken(const String& rawToken) {
  String token = rawToken;
  token.trim();
  if (token == activeToken) return;

  if (Blynk.connected()) {
    Blynk.disconnect();
  }

  activeToken = token;
  configured = false;
  if (activeToken.length() == 0) {
    Serial.println("[BLYNK] Auth Token kosong; koneksi dinonaktifkan.");
    return;
  }

  Blynk.config(activeToken.c_str());
  configured = true;
  lastTry = 0;
  Serial.println("[BLYNK] Auth Token diperbarui dari dashboard.");
}

void BlynkManagerN2::begin() {
  Serial.print("[BLYNK] Template ID: ");
  Serial.println(BLYNK_TEMPLATE_ID);
  Serial.print("[BLYNK] Template Name: ");
  Serial.println(BLYNK_TEMPLATE_NAME);
  applyToken(storage.getString("blynk_token"));
}

void BlynkManagerN2::update() {
  // Periksa perubahan token setiap loop, sehingga token baru tidak memerlukan upload firmware.
  String savedToken = storage.getString("blynk_token");
  savedToken.trim();
  if (savedToken != activeToken) {
    applyToken(savedToken);
  }

  if (!configured || !wifiManager.connected()) return;

  if (Blynk.connected()) {
    Blynk.run();
    return;
  }

  if (lastTry == 0 || millis() - lastTry >= BLYNK_RETRY_MS) {
    lastTry = millis();
    Serial.println("[BLYNK] Menghubungkan ke blynk.cloud:80 ...");
    // Beri waktu koneksi yang cukup untuk DNS dan autentikasi.
    bool ok = Blynk.connect(5000);
    if (ok) {
      Serial.println("[BLYNK] Terhubung.");
    } else {
      Serial.println("[BLYNK] Koneksi gagal; akan mencoba kembali.");
    }
  }
}

void BlynkManagerN2::syncRelay(uint8_t ch, bool state) {
  if (ch < 4 && Blynk.connected()) {
    Blynk.virtualWrite(BLYNK_VPINS[ch], state ? 1 : 0);
  }
}

void BlynkManagerN2::connectedSync() {
  Serial.println("[BLYNK] Sinkronisasi status relay CH1-CH4.");
  for (uint8_t i = 0; i < 4; i++) {
    Blynk.virtualWrite(BLYNK_VPINS[i], relay.getRelay(i) ? 1 : 0);
  }
}

bool BlynkManagerN2::connected() const {
  return Blynk.connected();
}

BLYNK_CONNECTED() {
  blynkManager.connectedSync();
}

// CH1 = V0
BLYNK_WRITE(V0) {
  relay.setRelay(0, param.asInt() != 0, SRC_BLYNK);
}

// CH2 = V1
BLYNK_WRITE(V1) {
  relay.setRelay(1, param.asInt() != 0, SRC_BLYNK);
}

// CH3 = V2
BLYNK_WRITE(V2) {
  relay.setRelay(2, param.asInt() != 0, SRC_BLYNK);
}

// CH4 = V3
BLYNK_WRITE(V3) {
  relay.setRelay(3, param.asInt() != 0, SRC_BLYNK);
}
