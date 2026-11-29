#pragma once
// Valeurs par défaut utilisées quand un champ est vide dans la page de config.
// Ajoute ce fichier au .gitignore si tu y mets des secrets.

#define DEFAULT_SSID             ""
#define DEFAULT_WPASS            ""

// IP fixe (celle de ton ancien wifi_connect.h). Mets "" pour le DHCP.
#define DEFAULT_WIFI_IP          "192.168.1.253"
#define DEFAULT_WIFI_GW          "192.168.1.254"
#define DEFAULT_WIFI_MASK        "255.255.255.0"
#define DEFAULT_WIFI_DNS1        "1.1.1.1" //Cloudflare
#define DEFAULT_WIFI_DNS2        "1.0.0.1" //Cloudflare

#define DEFAULT_WEATHER_APIKEY   "" // See: https://openweathermap.org/  // It's free to get an API key, but don't take more than 60 readings/minute!
#define DEFAULT_WEATHER_LAT      "48.8534"   // EXEMPLE (Paris) : remplace par tes coordonnées
#define DEFAULT_WEATHER_LONG     "2.3488"    // EXEMPLE (Paris) : remplace par tes coordonnées

#define DEFAULT_DOMOTICZ_APIKEY  ""          // chaîne base64 "utilisateur:motdepasse"
#define DEFAULT_DOMOTICZ_IP      ""          // ex. "192.168.1.20:8080"

#define DEFAULT_CAL_BIRTHDAY ""          // Adresse web vers ressources ICS (google ici)