// Requête HTTP GET.
// Seul un code 200 est un succès. Tout le reste (401 clé invalide, 404, 429 quota
// dépassé, 5xx, erreur réseau) met responseCode à -1 et vide responseString :
// les appelants qui testent "responseCode > 0" voient donc bien un échec.
void http_request(String url, int & responseCode, String & responseString, String header[] = nullptr) {

  HTTPClient http;

  // On n'affiche que l'adresse sans les paramètres (la clé API est dans l'URL)
  int q = url.indexOf('?');
  Serial.println(q > 0 ? url.substring(0, q) : url);

  responseString = "";

  if (!http.begin(url)) {
    Serial.println("> HTTP : begin() a échoué");
    responseCode = -1;
    return;
  }
  http.setTimeout(5000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  if (header != nullptr) {
    http.addHeader(header[0], header[1]);
  }

  int code = http.GET();

  if (code == HTTP_CODE_OK) {
    responseString = http.getString();
    responseCode = code;
  } else {
    if (code > 0) {
      Serial.printf("> HTTP : code %d\n", code);
    } else {
      Serial.printf("> HTTP : erreur %d (%s)\n", code, http.errorToString(code).c_str());
    }
    responseCode = -1;
  }

  // Free resources
  http.end();
}

void print_wakeup_reason() {
  esp_sleep_wakeup_cause_t wakeup_reason;

  wakeup_reason = esp_sleep_get_wakeup_cause();

  switch (wakeup_reason) {
    case ESP_SLEEP_WAKEUP_EXT0:     Serial.println("#REVEIL : Wakeup caused by external signal using RTC_IO"); break;
    case ESP_SLEEP_WAKEUP_EXT1:     Serial.println("#REVEIL : Wakeup caused by external signal using RTC_CNTL"); break;
    case ESP_SLEEP_WAKEUP_TIMER:    Serial.println("#REVEIL : Wakeup caused by timer"); break;
    case ESP_SLEEP_WAKEUP_TOUCHPAD: Serial.println("#REVEIL : Wakeup caused by touchpad"); break;
    case ESP_SLEEP_WAKEUP_ULP:      Serial.println("#REVEIL : Wakeup caused by ULP program"); break;
    default:                        Serial.printf("#REVEIL : Wakeup was not caused by deep sleep: %d\n", wakeup_reason); break;
  }
}

int tryRefresh(const String& name, std::function<bool()> updateFunc) {
  for (int attempt = 1; attempt <= apiRetries; attempt++) {
    if (updateFunc()) { // On exécute la fonction passée en paramètre
      Serial.printf("> %s : Succès (Essai %d)\n", name.c_str(), attempt);
      return true;
    }
    Serial.printf("> %s : Échec tentative %d/%d\n", name.c_str(), attempt, apiRetries);
    if (attempt < apiRetries) delay(retryPause);   // pas de pause après le dernier essai
  }
  return false;
}


time_t convertToEpoch(const char* dateStr) {
  if (dateStr == nullptr) return 0;   // champ absent : évite de planter dans sscanf

  struct tm tm;
  memset(&tm, 0, sizeof(tm));

  sscanf(dateStr, "%d-%d-%d %d:%d:%d",
         &tm.tm_year, &tm.tm_mon, &tm.tm_mday,
         &tm.tm_hour, &tm.tm_min, &tm.tm_sec);

  tm.tm_year -= 1900;  // struct tm attend années depuis 1900
  tm.tm_mon  -= 1;     // struct tm attend mois 0–11

  time_t epoch = mktime(&tm);

  //Serial.printf("%s - %ld \n", dateStr, (long)epoch);
  
  return epoch;
}

const char* get_dateJourLettre(struct tm *timeinfo) {
    static char buffer[60];
    
    const char* days[] = {"dimanche", "lundi", "mardi", "mercredi", "jeudi", "vendredi", "samedi"};
    const char* months[] = {"janvier", "février", "mars", "avril", "mai", "juin", "juillet", "août", "septembre", "octobre", "novembre", "décembre"};

    snprintf(buffer, sizeof(buffer), "%s %d %s", days[timeinfo->tm_wday], timeinfo->tm_mday, months[timeinfo->tm_mon]);

    return buffer;
}

const char* get_dateHeure(struct tm *timeinfo) {
        static char buffer[50];

        strftime(buffer, sizeof(buffer), "Dernière mise à jour : %d/%m %H:%M", timeinfo);

        return buffer;
    }

const char* get_dateCalendar(struct tm *timeinfo) {
        static char buffer[10];

        strftime(buffer, sizeof(buffer), "%m%d", timeinfo);

        return buffer;
}