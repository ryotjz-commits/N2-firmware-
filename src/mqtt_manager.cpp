#include "mqtt_manager.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "storage.h"
#include "wifi_manager.h"
#include "relay.h"
#include "activity_log.h"
#include "emqx_ca.h"

namespace {
  static const char DEFAULT_HOST[] = "zfff819f.aka.ap-southeast-1.emqxsl.com";
  static constexpr uint16_t DEFAULT_PORT = 8883;
  WiFiClientSecure tlsClient;
  PubSubClient mqttClient(tlsClient);
  String brokerHost; // Must outlive PubSubClient::setServer(const char*)
  String brokerCa;   // Must outlive WiFiClientSecure::setCACert(const char*)
  String commandTopic;
  String relayStateTopic;
  String statusTopic;
  uint32_t reconnectDelay(uint8_t attempt) {
    static const uint32_t delays[] = {3000UL, 6000UL, 12000UL, 30000UL, 60000UL};
    return delays[attempt < 5 ? attempt : 4];
  }
}

MqttManagerN2 mqttManager;
static void mqttMessageCallback(char* topic, uint8_t* payload, unsigned int length) {
  mqttManager.onMessage(topic, payload, length);
}

void MqttManagerN2::begin() {
  brokerHost = storage.getString("mqtt_host", DEFAULT_HOST);
  uint16_t port = (uint16_t)storage.getString("mqtt_port", String(DEFAULT_PORT)).toInt();
  if (!port) port = DEFAULT_PORT;
  deviceId = storage.getString("mqtt_device", "esp1");
  deviceId.trim();
  commandTopic = "novia/" + deviceId + "/cmd/#";
  relayStateTopic = "novia/" + deviceId + "/state/relay";
  statusTopic = "novia/" + deviceId + "/state/status";
  mqttClient.setServer(brokerHost.c_str(), port);
  mqttClient.setCallback(mqttMessageCallback);
  mqttClient.setBufferSize(1024);
  mqttClient.setKeepAlive(30);
  mqttClient.setSocketTimeout(5);
  brokerCa = storage.getString("mqtt_ca", String(EMQX_CA_CERT));
  if (!brokerCa.length()) brokerCa = String(EMQX_CA_CERT);
  brokerCa.trim();
  String username = storage.getString("mqtt_user");
  String password = storage.getString("mqtt_pass");
  configured = brokerHost.length() && deviceId.length() && username.length() && password.length() && brokerCa.length();
  if (brokerCa.length()) tlsClient.setCACert(brokerCa.c_str());
  else state = "sertifikat_ca_belum_diatur";
  if (configured) state = "menunggu_wifi";
  Serial.printf("[MQTT] Device=%s Host=%s Port=%u TLS=ON Config=%s\n", deviceId.c_str(), brokerHost.c_str(), port, configured ? "READY" : "INCOMPLETE");
}

bool MqttManagerN2::saveConfig(const String& id, const String& user, const String& pass,
                               const String& ca, const String& host, uint16_t port) {
  if (!storage.isReady() || !id.length() || id.length() > 24 || !user.length() || user.length() > 128 ||
      !pass.length() || pass.length() > 256 || !host.length() || host.length() > 253 || !port || ca.length() > 4096) return false;
  // CA is optional in the dashboard: use the bundled trusted root when blank.
  String caToSave = ca;
  if (!caToSave.length()) caToSave = String(EMQX_CA_CERT);
  // Raw-string CA bundle contains a leading newline; normalize before PEM checks.
  caToSave.trim();
  if (!caToSave.startsWith("-----BEGIN CERTIFICATE-----") ||
      caToSave.indexOf("-----END CERTIFICATE-----") < 0) return false;
  for (size_t i = 0; i < id.length(); ++i) {
    char c = id[i];
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
  }
  storage.putString("mqtt_device", id);
  storage.putString("mqtt_user", user);
  storage.putString("mqtt_pass", pass);
  storage.putString("mqtt_ca", caToSave);
  storage.putString("mqtt_host", host);
  storage.putString("mqtt_port", String(port));
  deviceId = id;
  configured = true;
  mqttClient.disconnect();
  begin();
  nextAttemptAt = 0;
  activityLog.add("MQTT", "Konfigurasi MQTT disimpan untuk " + id);
  return true;
}

void MqttManagerN2::connectIfReady() {
  if (!configured || !wifiManager.connected() || mqttClient.connected()) return;
  if ((int32_t)(millis() - nextAttemptAt) < 0) return;
  String user = storage.getString("mqtt_user");
  String pass = storage.getString("mqtt_pass");
  String clientId = "novia-" + deviceId + "-" + String((uint32_t)(ESP.getEfuseMac() & 0xFFFFFFFF), HEX);
  state = "menghubungkan";
  Serial.printf("[MQTT] Connecting as %s\n", clientId.c_str());
  String willPayload = "{\"online\":false,\"device\":\"" + deviceId + "\"}";
  if (mqttClient.connect(clientId.c_str(), user.c_str(), pass.c_str(), statusTopic.c_str(), 1, true, willPayload.c_str())) {
    state = "terhubung";
    retryCount = 0;
    mqttClient.subscribe(commandTopic.c_str(), 0);
    StaticJsonDocument<256> doc;
    doc["online"] = true;
    doc["device"] = deviceId;
    doc["ip"] = WiFi.localIP().toString();
    String payload; serializeJson(doc, payload);
    mqttClient.publish(statusTopic.c_str(), payload.c_str(), true);
    publishRelayState();
    activityLog.add("MQTT", "Terhubung ke EMQX");
    Serial.println("[MQTT] Connected; subscribed " + commandTopic);
  } else {
    state = "gagal_koneksi_" + String(mqttClient.state());
    nextAttemptAt = millis() + reconnectDelay(retryCount);
    if (retryCount < 5) ++retryCount;
    Serial.printf("[MQTT] Connect failed state=%d; retry scheduled\n", mqttClient.state());
  }
}

void MqttManagerN2::onMessage(char* topic, uint8_t* payload, unsigned int length) {
  String receivedTopic(topic);
  String expected = "novia/" + deviceId + "/cmd/relay";
  if (receivedTopic != expected || length == 0 || length > 512) return;
  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, payload, length);
  if (error) { Serial.println("[MQTT] Invalid relay JSON"); return; }
  bool changed = false;
  for (uint8_t i = 0; i < 4; ++i) {
    const char* key = i == 0 ? "ch1" : i == 1 ? "ch2" : i == 2 ? "ch3" : "ch4";
    if (!doc[key].is<int>() && !doc[key].is<bool>()) continue;
    int value = doc[key].is<bool>() ? (doc[key].as<bool>() ? 1 : 0) : doc[key].as<int>();
    if (value == 0 || value == 1) {
      bool before = relay.getRelay(i);
      relay.setRelay(i, value == 1, SRC_MQTT);
      changed |= before != relay.getRelay(i);
    }
  }
  if (changed) Serial.println("[MQTT] Relay command applied");
}

void MqttManagerN2::update() {
  if (!configured) return;
  if (!wifiManager.connected()) {
    if (mqttClient.connected()) mqttClient.disconnect();
    state = "wifi_offline_lokal_aktif";
    return;
  }
  if (!mqttClient.connected()) connectIfReady();
  else {
    mqttClient.loop();
    if ((uint32_t)(millis() - lastPublishAt) >= 60000UL) {
      publishRelayState();
      lastPublishAt = millis();
    }
  }
}

void MqttManagerN2::publishRelayState() {
  if (!mqttClient.connected()) return;
  StaticJsonDocument<256> doc;
  for (uint8_t i = 0; i < 4; ++i) {
    String key = "ch" + String(i + 1);
    doc[key] = relay.getRelay(i) ? 1 : 0;
  }
  doc["device"] = deviceId;
  doc["uptime"] = millis() / 1000UL;
  String payload; serializeJson(doc, payload);
  mqttClient.publish(relayStateTopic.c_str(), payload.c_str(), true);
}

bool MqttManagerN2::connected() const { return mqttClient.connected(); }

String MqttManagerN2::statusJson() const {
  String s; s.reserve(220);
  s = "{\"configured\":"; s += configured ? "true" : "false";
  s += ",\"connected\":" + String(connected() ? "true" : "false");
  s += ",\"state\":\"" + state + "\",\"deviceId\":\"" + deviceId + "\"}";
  return s;
}
