#pragma once
#include <Arduino.h>
#include "settings.h"

// ---------------------------------------------------------------
// Logs série activables par réglage (champ "debug" de la page web).
//  - debug = 0 (défaut) : le port série n'est pas ouvert, tout ce qui est écrit
//    avec Serial.print / println / printf est ignoré.
//  - debug = 1 : fonctionnement normal du port série.
//
// À inclure APRÈS toutes les bibliothèques : à la fin de ce fichier, "Serial"
// est redirigé vers debugSerial pour tout le code qui suit.
// ---------------------------------------------------------------
class DebugSerial : public Print {
 public:
  using Print::write;

  void setEnabled(bool on) { _enabled = on; }
  bool enabled() const { return _enabled; }

  void begin(unsigned long baud) {
    if (_enabled) Serial.begin(baud);   // ici "Serial" est encore le vrai port série
  }

  void flush() {
    if (_enabled) Serial.flush();
  }

  size_t write(uint8_t c) override {
    return _enabled ? Serial.write(c) : 1;
  }

  size_t write(const uint8_t* buffer, size_t size) override {
    return _enabled ? Serial.write(buffer, size) : size;
  }

 private:
  bool _enabled = false;
};

static DebugSerial debugSerial;

// À appeler en tout premier dans setup()
inline void debugBegin(unsigned long baud = 115200) {
  debugSerial.setEnabled(settings.getInt("debug", 0) != 0);
  debugSerial.begin(baud);
}

// Dès ici, tout "Serial" du code qui suit passe par debugSerial
#undef Serial
#define Serial debugSerial