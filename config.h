// ESP32
const int time_to_sleep = 1800; // plus utilisé : l'intervalle se règle dans la page web (réglage "sleep")

// Tentatives
const int maxRetries = 10;   // NTP : nombre de tentatives de synchronisation (1 s entre chaque)
const int apiRetries = 3;    // API : nombre d'essais par source
const int retryPause = 3000; // API : pause entre deux essais (ms)

// Use your own API key by signing up for a free developer account at https://openweathermap.org/
const char weather_lang[] = "fr";
const char weather_unit[] = "metric";
const char weather_url[] = "http://api.openweathermap.org";

const char nominis_url[] = "https://nominis.cef.fr/json/saintdujour.php";

const char ntpServer[] = "pool.ntp.org";
const char ntpTzInfo[] = "CET-1CEST,M3.5.0,M10.5.0/3"; // Gestion de l'offset pour Europe/Paris

// Domoticz
const char domoticz_endpoint[] = "json.htm?type=command&param=getdevices&used=true&order=Name";