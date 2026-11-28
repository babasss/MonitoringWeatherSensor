# MonitoringWeatherSensor

Station d'affichage météo et domotique sur **écran e-paper 7,5"** (800×480), pilotée par un **ESP32** en deep sleep.  
Au réveil, elle récupère la météo, la qualité de l'air, les températures Domoticz, le saint du jour et les anniversaires, met l'écran à jour, puis se rendort. L'appareil est **autonome** : WiFi, clés API et mises à jour du firmware se gèrent depuis une page web, sans recompiler.

---

## 🛠️ Fonctionnalités

- 🖼️ Affichage e-paper (GxEPD2, GDEW075T7) : date, saint du jour, anniversaires, météo actuelle et prévisions, rose des vents, qualité de l'air, plan de l'appartement avec les sondes Domoticz.
- 🌍 Données récupérées via Wi-Fi :
  - Météo et prévisions (OpenWeather)
  - Pollution de l'air
  - Domoticz (températures et humidité des pièces)
  - Nominis (saint du jour)
  - Anniversaires (calendrier ICS)
  - Heure et date (NTP)
- 😴 Deep sleep entre deux mises à jour (30 min par défaut, réglable). Nouvelle tentative au bout de 5 min si une source échoue.
- 🔋 Gestion de la batterie (écran « Battery Low » sous 5 %).
- ⚙️ **Configuration en flash** (WiFi, IP fixe optionnelle, clés API, coordonnées, URLs) via une page web, avec des valeurs par défaut.
- 📦 **Mise à jour du firmware par navigateur** (OTA), sans câble USB.
- 📶 Point d'accès `Meteo-Setup` avec portail captif si le WiFi n'est pas configuré.

---

## 📊 Cycle de fonctionnement

```mermaid
flowchart TD
    A["Réveil : minuteur ou RST"] --> B{"RST / mise sous tension<br/>ou WiFi non configuré ?"}
    B -- Oui --> S["Mode service<br/>page web (10 min d'inactivité)"]
    S --> R["Redémarrage"]
    R --> C
    B -- Non --> C["Connexion Wi-Fi"]
    C -- Échec --> X["Écran « No connection »<br/>nouvel essai dans 5 min"]
    C -- OK --> D["Synchronisation NTP"]
    D --> E["Appels API<br/>météo, pollution, Domoticz,<br/>Nominis, anniversaires"]
    E --> F["Dessin sur l'écran e-paper"]
    F --> G["Deep sleep"]
    X --> G
```

---

## 🧩 Modules

```mermaid
graph LR
    subgraph Core
        INO[MonitoringWeatherSensor.ino]
    end

    subgraph Affichage
        WI[WeatherIcons.h]
        FONT[Fonts/MonitoringWeatherIcon18pt7b.h]
    end

    subgraph Réseau
        WIFI[wifi_connect.h]
        API1[api_weather.h]
        API2[api_airPollution.h]
        API3[api_birthday.h]
        API4[api_domoticz.h]
        API5[api_nominis.h]
    end

    subgraph Configuration
        SET[settings.h]
        DEF[defaults.h]
        WEB[webportal.h]
        CONF[config.h]
    end

    subgraph Utilitaires
        BAT[battery.h]
        FUNC[functions.h]
    end

    INO --> Affichage
    INO --> Réseau
    INO --> Configuration
    INO --> Utilitaires
    WIFI --> SET
    API1 --> SET
    API4 --> SET
    WEB --> SET
    SET --> DEF
```

---

## 📁 Structure du projet

| Fichier | Description |
|---------|------------|
| `MonitoringWeatherSensor.ino` | Programme principal : réveil, mode service, cycle de mise à jour, dessin de l'écran. |
| `settings.h` | Réglages enregistrés en flash (NVS) et leurs valeurs par défaut. **Ajouter un champ = ajouter une ligne ici.** |
| `defaults.h` | Valeurs par défaut (WiFi, IP fixe, clés, coordonnées). **À ne pas publier.** |
| `webportal.h` | Page web de configuration, mise à jour du firmware, statut, point d'accès. |
| `wifi_connect.h` | Connexion WiFi (DHCP ou IP fixe) à partir des réglages. |
| `config.h` | Constantes non secrètes : serveur NTP, fuseau, langue, unités, endpoints. |
| `api_*.h` | Appels aux API (météo, pollution, Domoticz, Nominis, anniversaires). |
| `battery.h` | Niveau de batterie. |
| `WeatherIcons*.h`, `Fonts/` | Icônes et police personnalisée de l'écran. |
| `functions.h` | Fonctions auxiliaires (formats de date, relances d'API…). |

---

## 🔌 Matériel

- Carte **DFRobot FireBeetle 2 ESP32-E** (DFR0654)
- Écran e-paper **Good Display GDEW075T7** 7,5" 800×480 (contrôleur GD7965)
- Batterie Li-ion (optionnelle)

Broches de l'écran (bus SPI par défaut de la carte) :

| Signal | GPIO |
|--------|------|
| CS | 25 |
| DC | 22 |
| RST | 21 |
| BUSY | 4 |

La carte n'a pas de bouton BOOT : le mode service s'ouvre avec le bouton **RST**. Un bouton externe optionnel (entre une broche RTC et GND) se déclare avec `BUTTON_PIN` dans le `.ino`.

---

## ⚙️ Installation

1. Installer [Arduino IDE](https://www.arduino.cc/en/software) avec le support ESP32 (paquet **esp32 by Espressif Systems**), puis choisir la carte *FireBeetle 2 ESP32-E*.
2. Cloner le dépôt :
   ```bash
   git clone https://github.com/babasss/MonitoringWeatherSensor.git
   ```
3. Installer les bibliothèques :
   - [GxEPD2](https://github.com/ZinggJM/GxEPD2) (+ polices U8g2 pour l'affichage)
   - [ArduinoJson](https://arduinojson.org/)
   - Le reste (WiFi, WebServer, DNSServer, ESPmDNS, Update, Preferences, HTTPClient) est fourni par le paquet ESP32.
4. *Outils → Partition Scheme* : choisir un schéma **avec OTA** (par exemple « Default 4MB with spiffs » ou « Minimal SPIFFS (1.9MB APP with OTA) »). Ce choix doit rester le même pour les mises à jour suivantes.
5. *(Optionnel)* Copier `defaults.example.h` en `defaults.h` et y renseigner vos valeurs par défaut (voir ci-dessous).
6. Téléverser en USB **une première fois**.

---

## 🚀 Premier démarrage et configuration

1. Si aucun WiFi n'est enregistré, l'appareil crée le réseau **`Meteo-Setup`** et affiche sur l'écran « Mode service ».
2. Se connecter à ce réseau, puis ouvrir `http://192.168.4.1` (le portail captif y redirige en général).
3. Remplir la page, puis **Enregistrer et redémarrer**. L'appareil lance un premier cycle, affiche l'écran et se rendort.

### Réglages disponibles

| Clé | Description |
|-----|------------|
| `ssid`, `wpass` | WiFi (SSID et mot de passe). |
| `wifi_ip`, `wifi_gw`, `wifi_mask`, `wifi_dns1`, `wifi_dns2` | IP fixe. Vide ou `dhcp` = DHCP. |
| `weather_apikey` | Clé API météo. |
| `weather_lat`, `weather_long` | Coordonnées en degrés décimaux. |
| `domoticz_apikey` | Autorisation Basic : base64 de `utilisateur:motdepasse`. |
| `domoticz_ip` | Adresse de Domoticz (avec le port, par exemple `http://192.168.1.20:8080`). |
| `cal_birthday` | Adresse de la ressource calendrier ICS des anniversaires. |
| `host` | Nom d'hôte : l'appareil est joignable sur `nom.local`. |
| `admin` | Mot de passe de la page (identifiant : `admin`). Défaut : `admin`, **à changer**. |
| `sleep` | Minutes entre deux mises à jour (5 minimum, 30 par défaut). |

**Ordre de priorité d'une valeur** : valeur saisie dans la page, sinon valeur de `defaults.h`, sinon vide. Les champs secrets ne sont jamais renvoyés dans la page : elle indique seulement « défini » ou « non défini », et un champ laissé vide conserve la valeur actuelle.

> Les noms de clés font **15 caractères maximum** (limite du stockage NVS).

---

## 🔄 Mettre à jour l'appareil

### Ouvrir le mode service

Appuyer sur **RST** (ou brancher l'alimentation). L'écran affiche « Mode service » avec l'adresse à ouvrir : `http://meteo.local` ou l'IP indiquée. Identifiant `admin` et mot de passe admin.

Le mode service se ferme tout seul après **10 minutes sans action**, ou avec le bouton « Quitter le mode service ». Dans les deux cas, l'appareil redémarre, met l'écran à jour et se rendort.

### Envoyer un nouveau firmware

1. Incrémenter `FW_VERSION` dans `settings.h`.
2. Dans l'IDE : *Croquis → Exporter les binaires compilés*.
3. Récupérer `MonitoringWeatherSensor.ino.bin` (pas le fichier `.merged.bin`).
4. Dans la page, glisser le fichier dans « Mise à jour du firmware », puis *Envoyer le firmware*.
5. Attendre « Mise à jour réussie » : l'appareil redémarre sur la nouvelle version.

---

## 🧰 Dépannage

| Symptôme | Piste |
|----------|-------|
| RST n'ouvre pas le mode service | Ouvrir le moniteur série (115200) et lire `#RESET REASON` : `1` = mise sous tension / RST. |
| `meteo.local` ne répond pas | Utiliser l'IP affichée sur l'écran (mDNS parfois absent sous Android ou Windows). |
| Un champ ne garde pas sa valeur | Vérifier que la clé fait 15 caractères au plus (`KEY_TOO_LONG` dans le moniteur série). |
| « Échec : Not Enough Space » à l'envoi | Passer à un schéma de partition plus grand, puis reflasher en USB. |
| « Échec : Wrong Magic Byte » | Mauvais fichier : utiliser le `.ino.bin`, pas le `.merged.bin`. |
| Mot de passe admin oublié | Reflasher en USB en effaçant la flash, puis reconfigurer via `Meteo-Setup`. |

---

## 🔒 Sécurité

- La page web n'est **pas chiffrée** (HTTP) : à utiliser sur un réseau local de confiance uniquement.
- Le point d'accès `Meteo-Setup` est **ouvert** et n'existe que tant que le WiFi n'est pas configuré. Le mot de passe admin par défaut est `admin` : changez-le dès le premier réglage.
- Le firmware envoyé n'est ni signé ni vérifié, et il n'y a **pas de retour arrière automatique** : un firmware qui plante au démarrage se corrige en USB. Gardez le dernier `.bin` qui fonctionne.
- Ne publiez pas vos secrets : ajoutez `defaults.h` (et `config.h` s'il en contient) au `.gitignore`, et partagez plutôt un `defaults.example.h` sans valeurs sensibles.

---

## ⚠️ Points d'amélioration

- 🔁 Retour arrière automatique du firmware en cas de plantage au démarrage.
- 🔐 Mode service protégé par mot de passe (point d'accès WPA2) et HTTPS.
- 📝 Commentaires détaillés dans le code pour faciliter la maintenance.
- 🔧 Affichage en mode « hors ligne » plus riche en cas de perte du WiFi.
- ⚡ Réduire encore la consommation (durée de connexion, nombre d'appels API).

---

## 📄 Licence

À définir (par exemple **MIT License**).

---

## 🤝 Contributions

Les contributions sont les bienvenues !  
Merci de proposer vos améliorations via des **issues** ou **pull requests**.
