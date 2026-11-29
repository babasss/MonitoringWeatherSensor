#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------
// Mesure de la batterie LiPo 1S (3,7 V) sur FireBeetle 2 ESP32-E
//  - tension lue par un diviseur 1M + 1M sur GPIO34 (ADC1_CH6)
//  - lecture calibrée en usine (analogReadMilliVolts), 32 échantillons
//  - pourcentage par interpolation sur une courbe de décharge LiPo
//  - une seule mesure par réveil, lissée entre les réveils
// ---------------------------------------------------------------

#define BATTERY_PIN      34        // tension batterie / 2
#define BATTERY_DIVIDER  2.0f      // pont diviseur 1M + 1M
#define BATTERY_CAL      1.000f    // étalonnage : tension au multimètre / tension affichée
#define BATTERY_SAMPLES  32

// Tension à vide (au repos) -> pourcentage. Courbe typique d'une LiPo 1S.
struct BatteryPoint { float volt; float pct; };
static const BatteryPoint BATTERY_CURVE[] = {
  {4.20f, 100}, {4.11f, 90}, {4.02f, 80}, {3.95f, 70},
  {3.87f,  60}, {3.84f, 50}, {3.80f, 40}, {3.77f, 30},
  {3.73f,  20}, {3.69f, 10}, {3.61f,  5}, {3.27f,  0}
};
static const int BATTERY_CURVE_SIZE = sizeof(BATTERY_CURVE) / sizeof(BATTERY_CURVE[0]);

RTC_DATA_ATTR float rtc_battVolt = 0;   // tension lissée, conservée pendant le deep sleep
static float g_battVolt = 0;            // valeur de ce réveil
static bool  g_battMeasured = false;

// Lecture brute : médiane tronquée de BATTERY_SAMPLES échantillons
static float readBatteryVoltage() {
  analogReadResolution(12);
  analogSetPinAttenuation(BATTERY_PIN, ADC_11db);

  analogReadMilliVolts(BATTERY_PIN);   // lecture à blanc
  delay(5);

  uint32_t s[BATTERY_SAMPLES];
  for (int i = 0; i < BATTERY_SAMPLES; i++) {
    s[i] = analogReadMilliVolts(BATTERY_PIN);
    delay(2);
  }

  // Tri par insertion
  for (int i = 1; i < BATTERY_SAMPLES; i++) {
    uint32_t k = s[i];
    int j = i - 1;
    while (j >= 0 && s[j] > k) { s[j + 1] = s[j]; j--; }
    s[j + 1] = k;
  }

  // Moyenne des valeurs centrales (on écarte 25 % de chaque côté)
  int lo = BATTERY_SAMPLES / 4;
  int hi = BATTERY_SAMPLES - lo;
  uint32_t sum = 0;
  for (int i = lo; i < hi; i++) sum += s[i];
  float pinMv = (float)sum / (float)(hi - lo);

  return pinMv * BATTERY_DIVIDER * BATTERY_CAL / 1000.0f;   // volts
}

// Interpolation linéaire entre les points de la courbe
static float voltageToPercent(float v) {
  if (v >= BATTERY_CURVE[0].volt) return 100.0f;
  if (v <= BATTERY_CURVE[BATTERY_CURVE_SIZE - 1].volt) return 0.0f;
  for (int i = 0; i < BATTERY_CURVE_SIZE - 1; i++) {
    const BatteryPoint& hiPt = BATTERY_CURVE[i];
    const BatteryPoint& loPt = BATTERY_CURVE[i + 1];
    if (v <= hiPt.volt && v >= loPt.volt) {
      float t = (v - loPt.volt) / (hiPt.volt - loPt.volt);
      return loPt.pct + t * (hiPt.pct - loPt.pct);
    }
  }
  return 0.0f;
}

// À appeler le plus tôt possible après le réveil (avant WiFi et écran) :
// la batterie est alors peu sollicitée, donc la tension est plus fidèle.
// Si on ne l'appelle pas, la première lecture déclenche la mesure.
void battery_measure() {
  if (g_battMeasured) return;

  float v = readBatteryVoltage();

  // Lissage entre réveils, sauf changement brutal (USB branché, batterie remplacée)
  if (rtc_battVolt < 1.0f || fabsf(v - rtc_battVolt) > 0.20f) {
    rtc_battVolt = v;
  } else {
    rtc_battVolt = 0.6f * rtc_battVolt + 0.4f * v;
  }

  g_battVolt = rtc_battVolt;
  g_battMeasured = true;

  Serial.printf("Battery : mesure %.3f V, lissée %.3f V -> %.0f %%\n",
                v, g_battVolt, voltageToPercent(g_battVolt));
}

float batteryVoltage() {
  battery_measure();
  return g_battVolt;
}

float batteryPercentageLevel() {
  return voltageToPercent(batteryVoltage());
}

// Texte pour l'écran, par exemple "3.92V | 62%"
const char* battery_level() {
  static char buffer[20];
  snprintf(buffer, sizeof(buffer), "%.2fV | %.0f%%", batteryVoltage(), batteryPercentageLevel());
  return buffer;
}

// Compatibilité avec l'ancien nom
inline float voltagePin() { return batteryVoltage(); }