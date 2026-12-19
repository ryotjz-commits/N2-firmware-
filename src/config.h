#pragma once
#include <Arduino.h>

// Identitas template Blynk: ditetapkan di firmware saat kompilasi.
#define BLYNK_TEMPLATE_ID "TMPL643ZuW4to"
#define BLYNK_TEMPLATE_NAME "Novia Home"

// Konfigurasi perangkat keras N2 IOT
static constexpr uint8_t RELAY_COUNT = 4;
static constexpr uint8_t RELAY_PINS[RELAY_COUNT] = {23, 22, 21, 19};
static constexpr uint8_t BUTTON_PINS[RELAY_COUNT] = {32, 33, 25, 26};
static constexpr uint8_t BLYNK_VPINS[RELAY_COUNT] = {0, 1, 2, 3};
static constexpr bool RELAY_ACTIVE_HIGH = true;
static constexpr uint32_t BUTTON_DEBOUNCE_MS = 50;
static constexpr char AP_SSID[] = "N2 IOT";
static constexpr char AP_PASSWORD[] = "12345678";
static constexpr char AP_IP[] = "192.168.4.1";
static constexpr uint16_t WEB_PORT = 80;
static constexpr uint32_t WIFI_RETRY_MS = 15000;
static constexpr uint32_t BLYNK_RETRY_MS = 10000;
static constexpr uint32_t NTP_SYNC_INTERVAL_MS = 3600000UL;
static constexpr char NTP_SERVER[] = "pool.ntp.org";
static constexpr long GMT_OFFSET_SEC = 7L * 3600L; // WIB
static constexpr int DAYLIGHT_OFFSET_SEC = 0;
