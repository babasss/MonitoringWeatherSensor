#pragma once
#include <Arduino.h>
#include <Preferences.h>

#define FW_VERSION "1.0.9"   // à incrémenter à chaque nouveau firmware compilé

/*
1.0.5 OTA things
1.0.6 Modification battery measuer
1.0.9 Nominis : contrôle de la date renvoyée par le serveur + Logs série activables par réglage (debug)
*/

// Valeurs par défaut (fichier optionnel : s'il manque, tout est vide)
#if __has_include("defaults.h")
#include "defaults.h"
#endif
#ifndef DEFAULT_SSID
#define DEFAULT_SSID ""
#endif
#ifndef DEFAULT_WPASS
#define DEFAULT_WPASS ""
#endif
#ifndef DEFAULT_WIFI_IP
#define DEFAULT_WIFI_IP ""              // vide = DHCP
#endif
#ifndef DEFAULT_WIFI_GW
#define DEFAULT_WIFI_GW ""
#endif
#ifndef DEFAULT_WIFI_MASK
#define DEFAULT_WIFI_MASK "255.255.255.0"
#endif
#ifndef DEFAULT_WIFI_DNS1
#define DEFAULT_WIFI_DNS1 "1.1.1.1"
#endif
#ifndef DEFAULT_WIFI_DNS2
#define DEFAULT_WIFI_DNS2 "1.0.0.1"
#endif
#ifndef DEFAULT_WEATHER_APIKEY
#define DEFAULT_WEATHER_APIKEY ""
#endif
#ifndef DEFAULT_WEATHER_LAT
#define DEFAULT_WEATHER_LAT ""
#endif
#ifndef DEFAULT_WEATHER_LONG
#define DEFAULT_WEATHER_LONG ""
#endif
#ifndef DEFAULT_DOMOTICZ_APIKEY
#define DEFAULT_DOMOTICZ_APIKEY ""
#endif
#ifndef DEFAULT_DOMOTICZ_IP
#define DEFAULT_DOMOTICZ_IP ""
#endif
#ifndef DEFAULT_CAL_BIRTHDAY
#define DEFAULT_CAL_BIRTHDAY ""
#endif
#ifndef DEFAULT_DEBUG
#define DEFAULT_DEBUG "0"               // 1 = logs série activés par défaut (build de développement)
#endif

struct SettingField {
  const char* key;     // 15 caractères max (limite NVS)
  const char* label;
  bool secret;         // affiché en champ mot de passe, jamais renvoyé dans la page
  const char* def;     // valeur par défaut si le champ est vide
};

// Ajoute/retire ici les clés dont tu as besoin
static const SettingField SETTING_FIELDS[] = {
  // WiFi
  {"ssid",            "WiFi (SSID)",                                      false, DEFAULT_SSID},
  {"wpass",           "Mot de passe WiFi",                                true,  DEFAULT_WPASS},
  {"wifi_ip",         "IP fixe (vide ou dhcp = DHCP)",                    false, DEFAULT_WIFI_IP},
  {"wifi_gw",         "Passerelle",                                       false, DEFAULT_WIFI_GW},
  {"wifi_mask",       "Masque de sous-réseau",                            false, DEFAULT_WIFI_MASK},
  {"wifi_dns1",       "DNS principal",                                    false, DEFAULT_WIFI_DNS1},
  {"wifi_dns2",       "DNS secondaire",                                   false, DEFAULT_WIFI_DNS2},

  // Météo
  {"weather_apikey",  "Météo : clé API",                                  true,  DEFAULT_WEATHER_APIKEY},
  {"weather_lat",     "Météo : latitude",                                 false, DEFAULT_WEATHER_LAT},
  {"weather_long",    "Météo : longitude",                                false, DEFAULT_WEATHER_LONG},

  // Domoticz
  {"domoticz_apikey", "Domoticz : autorisation Basic (base64 user:mdp)",  true,  DEFAULT_DOMOTICZ_APIKEY},
  {"domoticz_ip",     "Domoticz : Adresse",                                false, DEFAULT_DOMOTICZ_IP},

  // Calendar
  {"cal_birthday",    "Default web url to ICS resource (google)",         false,  DEFAULT_CAL_BIRTHDAY},

  // Appareil
  {"host",            "Nom d'hôte (mDNS)",                                false, "meteo"},
  {"admin",           "Mot de passe admin (identifiant : admin)",         true,  "admin"},
  {"sleep",           "Intervalle de mise à jour (minutes)",              false, "30"},
  {"debug",           "Logs série (1 = activés, 0 = désactivés)",         false, DEFAULT_DEBUG},
};

class Settings {
 public:
  // Retourne la valeur enregistrée, ou la valeur par défaut si elle est vide
  String get(const char* key) {
    String def = defaultFor(key);
    Preferences p;
    p.begin("cfg", false);
    String v = p.getString(key, def);
    p.end();
    if (v.isEmpty()) v = def;
    return v;
  }
  int getInt(const char* key, int def) {
    String v = get(key);
    return v.isEmpty() ? def : v.toInt();
  }
  void set(const char* key, const String& v) {
    Preferences p;
    p.begin("cfg", false);
    p.putString(key, v);
    p.end();
  }
  void clearAll() {
    Preferences p;
    p.begin("cfg", false);
    p.clear();
    p.end();
  }

 private:
  String defaultFor(const char* key) {
    for (const auto& f : SETTING_FIELDS) {
      if (!strcmp(f.key, key)) return String(f.def);
    }
    return String("");
  }
};

static Settings settings;

// ---------------------------------------------------------------
// Compatibilité avec le code existant (api_*.h) : les anciens noms
// de config.h lisent désormais la flash (ou les valeurs par défaut).
// Ce sont des "const char*" valables jusqu'à la fin de l'instruction
// qui les utilise (snprintf, addHeader, concaténation...). Ne pas
// stocker le pointeur dans une variable.
// ---------------------------------------------------------------
#define domoticz_apikey (settings.get("domoticz_apikey").c_str())
#define weather_apikey  (settings.get("weather_apikey").c_str())
#define weather_lat     (settings.get("weather_lat").c_str())
#define weather_long    (settings.get("weather_long").c_str())
#define cal_birthday    (settings.get("cal_birthday").c_str())

// À activer seulement si domoticz_ip est aussi supprimé de config.h
// (sinon conflit de déclaration) :
//#define domoticz_ip   (settings.get("domoticz_ip").c_str())