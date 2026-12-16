#pragma once
#include <WiFi.h>

// 取得上游地址后才让客户端接入。把上游分配的 DNS 直接发给客户端。
inline bool shareNetwork(IPAddress address, IPAddress dns) {
  if (dns == IPAddress(0,0,0,0)) {
    Serial.println("Waiting for DNS");
    return false;
  }
  const uint8_t subnet = address[0] == 192 && address[1] == 168 && address[2] == 4 ? 83 : 4;
  const IPAddress local(192,168,subnet,1), first(192,168,subnet,2);
  if (!WiFi.AP.begin() ||
      !WiFi.AP.config(local, local, IPAddress(255,255,255,0), first, dns) ||
      !WiFi.AP.create(AP_NAME, AP_KEY) ||
      !WiFi.AP.waitStatusBits(ESP_NETIF_STARTED_BIT, 3000) ||
      !WiFi.AP.enableNAPT(true)) {
    Serial.println("Router start failed");
    WiFi.AP.end();
    return false;
  }
  Serial.printf("NAPT ready: %s  AP=%s  upstream=%s  DNS=%s\n", AP_NAME,
       local.toString().c_str(), address.toString().c_str(), dns.toString().c_str());
  return true;
}

inline void stopSharing() {
  WiFi.AP.enableNAPT(false);
  WiFi.AP.end();
  Serial.println("Stopped sharing: uplink down or changed");
}
