#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include "settings.h"
#include "wifi_connect.h"

struct ServiceInfo {
  String line1;
  String line2;
  String line3;
};

static WebServer g_server(80);
static DNSServer g_dns;
static bool g_apMode = false;
static bool g_done = false;
static unsigned long g_lastActivity = 0;
static unsigned long g_idleTimeout = 0;

// ---------------------------------------------------------------
// Habillage de la page (CSS + JS embarqués, aucune ressource externe)
// ---------------------------------------------------------------
static const char PAGE_CSS[] PROGMEM = R"rawliteral(
*{box-sizing:border-box}
:root{--bg:#f3f5f9;--card:#fff;--tx:#18212f;--mu:#64748b;--ln:#e2e8f0;--ac:#2563eb;--ac2:#1d4ed8;--ok:#15803d;--ko:#dc2626;--in:#f8fafc}
@media(prefers-color-scheme:dark){:root{--bg:#0b1120;--card:#141c2e;--tx:#e6ebf5;--mu:#8b98ad;--ln:#24304a;--ac:#3b82f6;--ac2:#60a5fa;--ok:#4ade80;--ko:#f87171;--in:#0f1729}}
body{margin:0;background:var(--bg);color:var(--tx);font:15px/1.5 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
.wrap{max-width:640px;margin:0 auto;padding:0 16px}
header{background:linear-gradient(135deg,#1e3a8a,#2563eb 60%,#38bdf8);color:#fff;padding:22px 0 56px}
header .wrap{display:flex;align-items:center;gap:14px}
.logo{font-size:34px;line-height:1}
h1{margin:0;font-size:21px}
header p{margin:0;opacity:.85;font-size:13px}
.badge{margin-left:auto;background:rgba(255,255,255,.18);padding:4px 10px;border-radius:99px;font-size:12px;white-space:nowrap}
main{margin-top:-36px;padding-bottom:24px}
.card{background:var(--card);border:1px solid var(--ln);border-radius:14px;padding:18px;margin:0 0 16px;box-shadow:0 1px 2px rgba(0,0,0,.04)}
.card h2{margin:0 0 12px;font-size:12px;letter-spacing:.07em;text-transform:uppercase;color:var(--mu)}
.card h3{margin:0 0 6px;font-size:18px}
.stats{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.stat{background:var(--in);border:1px solid var(--ln);border-radius:10px;padding:10px 12px;min-width:0}
.stat b{display:block;font-size:11px;font-weight:600;color:var(--mu);text-transform:uppercase;letter-spacing:.04em}
.stat span{font-weight:600;word-break:break-all}
label{display:block;font-size:13px;font-weight:600;margin:14px 0 4px}
.hint{font-size:12px;color:var(--mu);margin:4px 0 0}
input[type=text],input[type=password],input[type=number]{width:100%;padding:10px 12px;border:1px solid var(--ln);border-radius:9px;background:var(--in);color:var(--tx);font:inherit}
input:focus{outline:2px solid var(--ac);outline-offset:1px}
.pw{display:flex;gap:8px}
.pw input{flex:1;min-width:0}
.btn{appearance:none;border:0;border-radius:9px;padding:10px 16px;font:inherit;font-weight:600;cursor:pointer;background:var(--ac);color:#fff}
.btn:hover{background:var(--ac2)}
.btn.sec{background:var(--in);color:var(--tx);border:1px solid var(--ln)}
.btn.warn{background:transparent;color:var(--ko);border:1px solid var(--ko)}
.btn:disabled{opacity:.5;cursor:default}
.row{display:flex;gap:10px;flex-wrap:wrap;margin-top:14px}
.drop{display:block;border:2px dashed var(--ln);border-radius:12px;padding:24px 16px;text-align:center;color:var(--mu);cursor:pointer}
.drop.hot{border-color:var(--ac);background:var(--in)}
.drop input{display:none}
.prog{height:8px;border-radius:99px;background:var(--in);border:1px solid var(--ln);margin-top:12px;overflow:hidden}
.prog i{display:block;height:100%;width:0;background:var(--ac);transition:width .2s}
.note{font-size:13px;color:var(--mu);margin:10px 0 0}
.good{color:var(--ok)}
.bad{color:var(--ko)}
.timer{display:flex;align-items:center;gap:8px;font-size:13px;color:var(--mu);margin:0 0 14px}
.dot{width:8px;height:8px;border-radius:50%;background:var(--ok)}
footer{text-align:center;color:var(--mu);font-size:12px;padding:0 0 28px}
)rawliteral";

static const char PAGE_JS[] PROGMEM = R"rawliteral(
var $=function(s){return document.querySelector(s)};
document.querySelectorAll('[data-eye]').forEach(function(b){b.onclick=function(){
  var i=b.previousElementSibling,h=i.type==='password';
  i.type=h?'text':'password';b.textContent=h?'Masquer':'Afficher'}});

var file=$('#fw'),btn=$('#upbtn'),bar=$('#bar'),msg=$('#upmsg'),drop=$('#drop');
var remaining=null,stopped=false;

function pick(){
  var f=file.files[0];
  $('#fname').textContent=f?f.name+' ('+Math.round(f.size/1024)+' Ko)':'Choisir ou déposer un fichier .bin';
  btn.disabled=!f;
}
file.onchange=pick;
['dragenter','dragover'].forEach(function(e){drop.addEventListener(e,function(ev){ev.preventDefault();drop.classList.add('hot')})});
['dragleave','drop'].forEach(function(e){drop.addEventListener(e,function(ev){ev.preventDefault();drop.classList.remove('hot')})});
drop.addEventListener('drop',function(ev){if(ev.dataTransfer.files.length){file.files=ev.dataTransfer.files;pick()}});

btn.onclick=function(){
  var f=file.files[0];if(!f)return;
  var x=new XMLHttpRequest(),fd=new FormData();
  fd.append('fw',f,f.name);
  x.open('POST','/update');
  x.upload.onprogress=function(e){if(e.lengthComputable){
    var p=Math.round(e.loaded*100/e.total);
    bar.style.width=p+'%';msg.className='note';msg.textContent='Envoi : '+p+' %'}};
  x.onload=function(){
    var ok=x.status===200&&x.responseText.indexOf('OK')===0;
    msg.className=ok?'note good':'note bad';
    msg.textContent=ok?'Mise à jour réussie, redémarrage de l\u2019appareil…':(x.responseText||('Erreur '+x.status));
    if(ok)stopped=true;else btn.disabled=false};
  x.onerror=function(){msg.className='note bad';msg.textContent='Connexion perdue pendant l\u2019envoi';btn.disabled=false};
  btn.disabled=true;msg.className='note';msg.textContent='Envoi…';x.send(fd)
};

function fmt(s){var m=Math.floor(s/60),r=s%60;return m+':'+(r<10?'0':'')+r}
function poll(){
  if(stopped)return;
  fetch('/status',{cache:'no-store'}).then(function(r){return r.json()}).then(function(s){
    remaining=s.remaining;
    $('#rssi').textContent=s.ap?'—':s.rssi+' dBm';
    $('#heap').textContent=Math.round(s.heap/1024)+' Ko';
    $('#up').textContent=fmt(s.uptime);
  }).catch(function(){remaining=-1});
}
setInterval(poll,5000);
setInterval(function(){
  var t=$('#timer'),d=$('#dot');
  if(remaining===null)return;
  if(remaining<0||stopped){
    t.textContent=stopped?'Appareil en cours de redémarrage':'Mode service terminé : l\u2019appareil s\u2019est rendormi';
    d.style.background='#94a3b8';return}
  if(remaining>0)remaining--;
  t.textContent='Fermeture automatique dans '+fmt(remaining)+' en l\u2019absence d\u2019action';
},1000);
poll();
)rawliteral";

inline String htmlEsc(String s) {
  s.replace("&", "&amp;");
  s.replace("'", "&#39;");
  s.replace("\"", "&quot;");
  s.replace("<", "&lt;");
  s.replace(">", "&gt;");
  return s;
}

inline String pageStart(const String& subtitle) {
  String h = "<!doctype html><html lang='fr'><head><meta charset='utf-8'>"
             "<meta name='viewport' content='width=device-width,initial-scale=1'>"
             "<meta name='color-scheme' content='light dark'>"
             "<title>Station météo</title><style>";
  h += PAGE_CSS;
  h += "</style></head><body><header><div class='wrap'><div class='logo'>&#9728;&#65039;</div><div><h1>Station météo</h1><p>";
  h += subtitle;
  h += "</p></div><span class='badge'>v" FW_VERSION "</span></div></header><main class='wrap'>";
  return h;
}

inline String pageEnd(bool withScript) {
  String h = "</main><footer>Firmware " FW_VERSION " · compilé le " __DATE__ "</footer>";
  if (withScript) {
    h += "<script>";
    h += PAGE_JS;
    h += "</script>";
  }
  h += "</body></html>";
  return h;
}

inline void sendMessage(const String& title, const String& text) {
  String h = pageStart("Mode service");
  h += "<div class='card'><h3>";
  h += title;
  h += "</h3><p class='note'>";
  h += text;
  h += "</p></div>";
  h += pageEnd(false);
  g_server.send(200, "text/html", h);
}

// ---------------------------------------------------------------
// Authentification (aucune tant que le WiFi n'est pas configuré)
// touch = false : ne repousse pas la fermeture automatique
// ---------------------------------------------------------------
inline bool authOk(bool touch = true) {
  if (touch) g_lastActivity = millis();
  if (settings.get("ssid").isEmpty()) return true;
  String pw = settings.get("admin");
  if (!g_server.authenticate("admin", pw.c_str())) {
    g_server.requestAuthentication();
    return false;
  }
  return true;
}

// ---------------------------------------------------------------
// Construction du formulaire de configuration
// ---------------------------------------------------------------
// Groupe d'affichage d'un champ (index dans GROUP_TITLES)
inline int groupOf(const char* k) {
  if (!strcmp(k, "ssid") || !strcmp(k, "wpass") || !strncmp(k, "wifi_", 5)) return 0;
  if (!strncmp(k, "weather_", 8)) return 1;
  if (!strncmp(k, "domoticz_", 9)) return 2;
  if (!strncmp(k, "cal_", 4)) return 3;
  return 4;
}
static const char* GROUP_TITLES[] = {"Réseau WiFi", "Météo", "Domoticz", "Calendar", "Appareil"};
static const int GROUP_COUNT = sizeof(GROUP_TITLES) / sizeof(GROUP_TITLES[0]);

inline const char* hintFor(const char* k) {
  if (!strcmp(k, "wifi_ip"))         return "Laisser vide ou écrire dhcp pour une adresse automatique.";
  if (!strcmp(k, "weather_lat"))     return "Degrés décimaux, par exemple 48.8534.";
  if (!strcmp(k, "weather_long"))    return "Degrés décimaux, par exemple 2.3488.";
  if (!strcmp(k, "domoticz_apikey")) return "Chaîne base64 de utilisateur:motdepasse.";
  if (!strcmp(k, "domoticz_ip"))     return "Adresse avec le port, par exemple http|https://192.168.1.20:8080.";
  if (!strcmp(k, "cal_birthday"))    return "Adresse entière de la resource calendar ICS : http://.....";
  if (!strcmp(k, "host"))            return "L'appareil sera joignable sur nom.local.";
  if (!strcmp(k, "admin"))           return "Identifiant : admin. Laisser vide pour ne pas changer.";
  if (!strcmp(k, "sleep"))           return "Minutes entre deux mises à jour de l'écran (5 minimum).";
  return "";
}

// Un champ du formulaire. Non secret : pré-rempli avec la valeur enregistrée
// (ou la valeur par défaut). Secret : jamais renvoyé, seulement "défini" ou "non défini".
inline String fieldHtml(const SettingField& f) {
  String h = "<label for='";
  h += f.key;
  h += "'>";
  h += f.label;
  h += "</label>";
  if (f.secret) {
    bool isSet = !settings.get(f.key).isEmpty();
    h += "<div class='pw'><input id='";
    h += f.key;
    h += "' name='";
    h += f.key;
    h += "' type='password' autocomplete='new-password' placeholder='";
    h += isSet ? "défini · laisser vide pour conserver" : "non défini";
    h += "'><button type='button' class='btn sec' data-eye>Afficher</button></div>";
  } else {
    bool isNum = !strcmp(f.key, "sleep");
    h += "<input id='";
    h += f.key;
    h += "' name='";
    h += f.key;
    h += isNum ? "' type='number' min='5' max='1440' value='" : "' type='text' autocomplete='off' autocapitalize='off' spellcheck='false' value='";
    h += htmlEsc(settings.get(f.key));   // valeur existante
    h += "'>";
  }
  const char* hint = hintFor(f.key);
  if (hint[0]) {
    h += "<p class='hint'>";
    h += hint;
    h += "</p>";
  }
  return h;
}

inline String statHtml(const char* label, const String& value, const char* id = nullptr) {
  String h = "<div class='stat'><b>";
  h += label;
  h += "</b><span";
  if (id) {
    h += " id='";
    h += id;
    h += "'";
  }
  h += ">";
  h += htmlEsc(value);
  h += "</span></div>";
  return h;
}

inline String mmss(unsigned long s) {
  String r = String(s % 60);
  if (r.length() < 2) r = "0" + r;
  return String(s / 60) + ":" + r;
}

// ---------------------------------------------------------------
// Pages et API
// ---------------------------------------------------------------
inline void handleRoot() {
  if (!authOk()) return;
  String host = settings.get("host");

  String sub = "Mode service";
  if (g_apMode) {
    sub += " · point d'accès";
  } else {
    sub += " · ";
    sub += host;
  }
  String h = pageStart(sub);

  // Compte à rebours
  h += "<div class='timer'><span class='dot' id='dot'></span><span id='timer'>Mode service actif</span></div>";

  // Statut
  String net = g_apMode ? String("Meteo-Setup") : WiFi.SSID();
  String ip = g_apMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
  String rssi = g_apMode ? String("—") : String(WiFi.RSSI()) + " dBm";
  h += "<div class='card'><h2>Statut</h2><div class='stats'>";
  h += statHtml("Réseau", net);
  h += statHtml("Adresse IP", ip);
  h += statHtml("Nom", host + ".local");
  h += statHtml("Signal", rssi, "rssi");
  h += statHtml("Mémoire libre", String(ESP.getFreeHeap() / 1024) + " Ko", "heap");
  h += statHtml("En marche", mmss(millis() / 1000), "up");
  h += "</div></div>";

  // Configuration
  h += "<form method='POST' action='/save'>";
  for (int g = 0; g < GROUP_COUNT; g++) {
    String body;
    for (const auto& f : SETTING_FIELDS) {
      if (groupOf(f.key) == g) body += fieldHtml(f);
    }
    if (body.isEmpty()) continue;
    h += "<div class='card'><h2>";
    h += GROUP_TITLES[g];
    h += "</h2>";
    h += body;
    h += "</div>";
  }
  h += "<div class='card'><button class='btn' type='submit'>Enregistrer et redémarrer</button>"
       "<p class='note'>L'appareil redémarre, rafraîchit l'écran puis se rendort.</p></div>";
  h += "</form>";

  // Mise à jour du firmware
  h += "<div class='card'><h2>Mise à jour du firmware</h2>"
       "<label class='drop' id='drop' for='fw'><span id='fname'>Choisir ou déposer un fichier .bin</span>"
       "<input type='file' id='fw' accept='.bin'></label>"
       "<div class='prog'><i id='bar'></i></div>"
       "<p class='note' id='upmsg'>Utilise le fichier .ino.bin exporté depuis l'IDE Arduino.<br />"
       "Les firmware compilés sont sur <a href='https://github.com/babasss/MonitoringWeatherSensor/tree/main/build'>Github</a></p>"
       "<div class='row'><button class='btn' type='button' id='upbtn' disabled>Envoyer le firmware</button></div></div>";

  // Zone sensible
  h += "<div class='card'><h2>Actions</h2><div class='row' style='margin-top:0'>"
       "<form method='POST' action='/done'><button class='btn sec' type='submit'>Quitter le mode service</button></form>"
       "<form method='POST' action='/reset' onsubmit=\"return confirm('Effacer toute la configuration ?')\">"
       "<button class='btn warn' type='submit'>Reset usine</button></form></div></div>";

  h += pageEnd(true);
  g_server.send(200, "text/html", h);
}

inline void handleStatus() {
  if (!authOk(false)) return;   // n'allonge pas le délai de fermeture
  long elapsed = (long)((millis() - g_lastActivity) / 1000);
  long rem = (long)(g_idleTimeout / 1000) - elapsed;
  if (rem < 0) rem = 0;
  String j = "{\"remaining\":" + String(rem) +
             ",\"ap\":" + String(g_apMode ? "true" : "false") +
             ",\"rssi\":" + String(WiFi.RSSI()) +
             ",\"heap\":" + String(ESP.getFreeHeap()) +
             ",\"uptime\":" + String(millis() / 1000) + "}";
  g_server.send(200, "application/json", j);
}

inline void handleSave() {
  if (!authOk()) return;
  for (const auto& f : SETTING_FIELDS) {
    String v = g_server.arg(f.key);
    if (f.secret && v.isEmpty()) continue;  // champ secret vide = inchangé
    if (!f.secret) v.trim();
    settings.set(f.key, v);
  }
  sendMessage("Configuration enregistrée", "L'appareil redémarre. L'écran va se rafraîchir, puis il se rendormira.");
  delay(500);
  ESP.restart();
}

inline void handleUpdateDone() {
  if (!authOk()) return;
  bool ok = !Update.hasError();
  g_server.send(200, "text/plain; charset=utf-8", ok ? String("OK, redémarrage...") : String("Échec : ") + Update.errorString());
  delay(500);
  if (ok) ESP.restart();
}

inline void handleUpdateUpload() {
  String pw = settings.get("admin");
  bool needAuth = !settings.get("ssid").isEmpty();
  if (needAuth && !g_server.authenticate("admin", pw.c_str())) return;

  HTTPUpload& up = g_server.upload();
  g_lastActivity = millis();
  if (up.status == UPLOAD_FILE_START) {
    Update.begin(UPDATE_SIZE_UNKNOWN);
  } else if (up.status == UPLOAD_FILE_WRITE) {
    Update.write(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END) {
    Update.end(true);
  }
}

// Démarre le réseau (WiFi maison, sinon point d'accès) et le serveur web
inline ServiceInfo serviceStart() {
  ServiceInfo info;
  String host = settings.get("host");

  if (connectWiFiFromSettings() == WL_CONNECTED) {
    g_apMode = false;
    MDNS.begin(host.c_str());
    MDNS.addService("http", "tcp", 80);
    info.line1 = "http://" + host + ".local";
    info.line2 = "ou http://" + WiFi.localIP().toString();
    info.line3 = "Identifiant : admin";
  } else {
    g_apMode = true;
    WiFi.mode(WIFI_AP);
    WiFi.softAP("Meteo-Setup");
    g_dns.start(53, "*", WiFi.softAPIP());  // portail captif
    info.line1 = "Connecte-toi au WiFi : Meteo-Setup";
    info.line2 = "puis ouvre http://192.168.4.1";
    info.line3 = "";
  }

  g_server.on("/", HTTP_GET, handleRoot);
  g_server.on("/status", HTTP_GET, handleStatus);
  g_server.on("/save", HTTP_POST, handleSave);
  g_server.on("/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
  g_server.on("/done", HTTP_POST, []() {
    if (!authOk()) return;
    sendMessage("Retour en veille", "Le mode service est terminé. Tu peux fermer cette page.");
    g_done = true;
  });
  g_server.on("/reset", HTTP_POST, []() {
    if (!authOk()) return;
    settings.clearAll();
    sendMessage("Configuration effacée", "L'appareil redémarre avec les valeurs par défaut.");
    delay(500);
    ESP.restart();
  });
  g_server.onNotFound([]() {
    g_server.sendHeader("Location", "/", true);
    g_server.send(302, "text/plain", "");
  });
  g_server.begin();
  return info;
}

// Boucle bloquante : sort après inactivité ou clic sur "Quitter"
inline void serviceRun(unsigned long idleTimeoutMs) {
  g_idleTimeout = idleTimeoutMs;
  g_lastActivity = millis();
  g_done = false;
  while (!g_done && millis() - g_lastActivity < idleTimeoutMs) {
    if (g_apMode) g_dns.processNextRequest();
    g_server.handleClient();
    delay(2);
  }
  g_server.stop();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}