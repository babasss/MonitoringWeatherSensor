#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include "settings.h"

int wifi_signal; 

// Applique l'IP fixe si elle est configurée (vide ou "dhcp" = DHCP)
static bool applyStaticIP() {
  String ip = settings.get("wifi_ip");
  if (ip.isEmpty() || ip.equalsIgnoreCase("dhcp")) return false;

  IPAddress local_IP, gateway, subnet, primaryDNS, secondaryDNS;
  if (!local_IP.fromString(ip) ||
      !gateway.fromString(settings.get("wifi_gw")) ||
      !subnet.fromString(settings.get("wifi_mask"))) {
    Serial.println("> IP fixe invalide : DHCP utilisé");
    return false;
  }
  if (!primaryDNS.fromString(settings.get("wifi_dns1")))   primaryDNS = IPAddress(1, 1, 1, 1);    // CloudFlare
  if (!secondaryDNS.fromString(settings.get("wifi_dns2"))) secondaryDNS = IPAddress(1, 0, 0, 1);  // CloudFlare

  WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS);
  return true;
}

uint8_t StartWiFi() {
  String ssid = settings.get("ssid");
  String pass = settings.get("wpass");
  String host = settings.get("host");

  if (ssid.isEmpty()) {
    Serial.println("> Pas de SSID configuré");
    return WL_NO_SSID_AVAIL;
  }

  Serial.print("\r\n> Connecting to: "); Serial.println(ssid);
  WiFi.disconnect();
  WiFi.mode(WIFI_STA); // switch off AP
  WiFi.setHostname(host.c_str());
  WiFi.setAutoReconnect(true);

  applyStaticIP();   // doit être appelé avant WiFi.begin()
  WiFi.begin(ssid.c_str(), pass.c_str());

  unsigned long start = millis();
  uint8_t connectionStatus;

  bool AttemptConnection = true;
  while (AttemptConnection) {
    connectionStatus = WiFi.status();
    if (millis() > start + 15000) { // Wait 15-secs maximum
      AttemptConnection = false;
    }
    if (connectionStatus == WL_CONNECTED || connectionStatus == WL_CONNECT_FAILED) {
      AttemptConnection = false;
    }
    delay(50);
  }

  if (connectionStatus == WL_CONNECTED) {
    //wifi_signal = WiFi.RSSI(); // Get Wifi Signal strength now, because the WiFi will be turned off to save power!
    //Serial.println("> WiFi connected at: " + WiFi.localIP().toString() + " with signal = " + String(wifi_signal));
    Serial.println("Wi-Fi Configuration:");
    Serial.print("SSID: ");
    Serial.println(WiFi.SSID());  // SSID name of the connected network

    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());  // Local IP address assigned by the router

    Serial.print("Subnet Mask: ");
    Serial.println(WiFi.subnetMask());  // Subnet Mask of the network

    Serial.print("Gateway IP: ");
    Serial.println(WiFi.gatewayIP());  // Gateway IP (usually your router's IP)

    Serial.print("DNS Server 1: ");
    Serial.println(WiFi.dnsIP(0));  // Primary DNS server IP

    Serial.print("DNS Server 2: ");
    Serial.println(WiFi.dnsIP(1));  // Secondary DNS server IP

    Serial.print("MAC Address: ");
    Serial.println(WiFi.macAddress());  // MAC address of the ESP32

    Serial.print("Signal Strength (RSSI): ");
    Serial.println(WiFi.RSSI());  // Wi-Fi signal strength in dBm
  }
  else Serial.println("> WiFi connection *** FAILED ***");

  return connectionStatus;
}

void StopWiFi() {
  WiFi.disconnect();
  WiFi.mode(WIFI_OFF);
  Serial.println("> WiFi disconnect");
}

// Alias utilisé par le .ino et le mode service
inline wl_status_t connectWiFiFromSettings() {
  return (wl_status_t)StartWiFi();
}