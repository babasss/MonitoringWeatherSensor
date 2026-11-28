// ESP32
const int time_to_sleep = 1800; // temps de sommeil en secondes (1800 = 30min)

// API
const int maxRetries = 10; // nombre d'essai pour joindre l'API
const int retryPause = 10000;

// Use your own API key by signing up for a free developer account at https://openweathermap.org/
const char weather_lang[] = "fr";
const char weather_unit[] = "metric";
const char weather_url[] = "http://api.openweathermap.org";

const char nominis_url[] = "https://nominis.cef.fr/json/saintdujour.php";

const char ntpServer[] = "pool.ntp.org";
const char ntpTzInfo[] = "CET-1CEST,M3.5.0,M10.5.0/3"; // Gestion de l'offset pour Europe/Paris

// Domoticz
const char domoticz_endpoint[] = "json.htm?type=command&param=getdevices&used=true&order=Name";