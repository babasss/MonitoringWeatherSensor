class Nominis {
public:
    JsonDocument docNominis;
    bool dateMatches = false;   // la date renvoyée par le serveur est bien celle de l'ESP32

    // t = date locale. On la demande explicitement et on contrôle la réponse.
    // Retourne true si la requête et le parsing ont réussi (voir dateMatches pour la date).
    bool refresh(struct tm* t = nullptr) {
        int responseCode;
        String responseString;

        String url = nominis_url;
        if (t != nullptr) {
            char q[40];
            snprintf(q, sizeof(q), "?jour=%d&mois=%d&annee=%d", t->tm_mday, t->tm_mon + 1, t->tm_year + 1900);
            url += q;
        }

        http_request(url, responseCode, responseString);

        if (responseCode > 0) {
            // On ne garde que la date du serveur et le nom (le champ "contenu" est du HTML volumineux)
            JsonDocument filter;
            filter["response"]["query"] = true;
            filter["response"]["saintdujour"]["nom"] = true;

            docNominis.clear();
            DeserializationError error = deserializeJson(docNominis, responseString, DeserializationOption::Filter(filter));

            if (error) {
                Serial.print("Erreur de parsing Nominis: ");
                Serial.println(error.f_str());
                return false;
            }

            if (docNominis["response"]["saintdujour"]["nom"].isNull()) {
                Serial.println("> Nominis : réponse sans nom de saint");
                return false;
            }

            // Contrôle de la date renvoyée par le serveur (champs jour / mois)
            dateMatches = true;
            if (t != nullptr) {
                int srvJour = docNominis["response"]["query"]["jour"].as<String>().toInt();
                int srvMois = docNominis["response"]["query"]["mois"].as<String>().toInt();
                dateMatches = (srvJour == t->tm_mday && srvMois == t->tm_mon + 1);
                Serial.printf("> Nominis : date serveur %d/%d, date locale %d/%d -> %s\n",
                              srvJour, srvMois, t->tm_mday, t->tm_mon + 1,
                              dateMatches ? "OK" : "DECALAGE");
            }

            docNominis.shrinkToFit(); // Toujours utile pour optimiser la RAM
            return true;
        } 
        return false;
    }

    const char* get_saintDuJour() {
        // Accès direct beaucoup plus simple
        const char* nom = docNominis["response"]["saintdujour"]["nom"];
        return nom ? nom : "Inconnu"; // Sécurité si le champ est absent
    }
};