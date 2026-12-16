#include <Arduino.h>
#include <PPP.h>
#include "Settings.h"
#include "Sharing.h"

bool modemReady = false, sharing = false;
uint32_t nextDial = 0, dialStart = 0;
bool dialing = false;
IPAddress previousIP, previousDNS;

void setup() {
  Serial.begin(115200);
  if (!APN[0] || strlen(AP_KEY) < 8 || strlen(AP_KEY) > 63) {
    Serial.println("Set carrier APN and Wi-Fi password in Settings.h");
    return;
  }
  Network.begin();
  delay(2500);
  PPP.setApn(APN);
  if (SIM_PIN[0]) PPP.setPin(SIM_PIN);
  PPP.setPins(MODEM_TX, MODEM_RX);
  modemReady = PPP.begin(PPP_MODEM_SIM7600, 1, 115200);
  if (!modemReady) Serial.println("Modem not responding: check power and UART, then reset ESP32");
}

void loop() {
  delay(500);
  if (!modemReady) return;
  if (PPP.hasIP()) {
    dialing = false;
    if (sharing && (previousIP != PPP.localIP() || previousDNS != PPP.dnsIP())) {
      stopSharing();
      sharing = false;
    }
    if (!sharing) {
      PPP.setDefault();
      previousIP = PPP.localIP();
      previousDNS = PPP.dnsIP();
      sharing = shareNetwork(previousIP, previousDNS);
      if (!sharing) delay(3000);
    }
    return;
  }
  if (sharing) {
    stopSharing();
    sharing = false;
  }
  if (dialing) {
    if (millis() - dialStart < 60000) return;
    dialing = false;
    Serial.println("PPP timed out");
  }
  // 取得 IP 和启动热点是两个阶段。即使 DNS 尚未到达就掉线，
  // 也要先退出数据模式，才能查询注册状态并重新拨号。
  if (PPP.mode() == ESP_MODEM_MODE_DATA) {
    if (!PPP.mode(ESP_MODEM_MODE_COMMAND)) {
      Serial.println("Waiting for modem command mode");
      delay(2000);
      return;
    }
    nextDial = millis() + 5000;
  }
  if (int32_t(millis() - nextDial) < 0) return;
  nextDial = millis() + 10000;
  if (!PPP.attached()) {
    Serial.println("Waiting for LTE registration");
    return;
  }
  Serial.println("Dialing over PPP...");
  dialing = PPP.mode(ESP_MODEM_MODE_DATA);
  dialStart = millis();
}
