#pragma once
#include <Arduino.h>

class MqttManagerN2 {
public:
  void begin();
  void update();
  bool connected() const;
  void publishRelayState();
  void publishAutomationState();
  void publishAck(const String& requestId, bool ok, const String& message);
  String statusJson() const;
  void onMessage(char* topic, uint8_t* payload, unsigned int length);
  bool saveConfig(const String& deviceId, const String& username, const String& password,
                  const String& caCertificate, const String& host, uint16_t port);
private:
  void connectIfReady();
  String deviceId;
  String state = "belum_dikonfigurasi";
  uint32_t nextAttemptAt = 0;
  uint32_t lastPublishAt = 0;
  uint8_t retryCount = 0;
  bool configured = false;
};
extern MqttManagerN2 mqttManager;
