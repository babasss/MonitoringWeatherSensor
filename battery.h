#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------
// Mesure de la batterie LiPo 1S (3,7 V) sur FireBeetle 2 ESP32-E
//  - tension lue par un diviseur 1M + 1M sur GPIO34 (ADC1_CH6)
//  - 32 échantillons, moyenne des valeurs centrales
//  - tension = brut * K + C (constantes issues de BatteryCalibration.ino)
//  - pourcentage (0 à 100) par interpolation sur une courbe de décharge LiPo
//  - une seule mesure par réveil, lissée entre les réveils
// ---------------------------------------------------------------

#define BATTERY_PIN         34        // tension batterie / 2
#define BATTERY_DIVIDER     2.0f      // pont diviseur 1M + 1M (mode 1 uniquement)

// Conversion de la tension :
//   0 = comptes bruts x K + C (à étalonner avec BatteryCalibration.ino)
//   1 = millivolts calibrés en usine (diagnostic : sous-estime avec le pont 1M + 1M)
#define BATTERY_ADC_MODE    0

// Valeurs avec étalonnage
#define BATTERY_RAW_K  0.00169219f
#define BATTERY_RAW_C  0.00000f

#define BATTERY_SAMPLES     32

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

static float g_rawAvg = 0;              // pour le diagnostic
static float g_vRaw = 0;                // tension par brut * K + C
static float g_vCal = 0;                // tension par les mV calibrés

// Tri par insertion, puis moyenne des valeurs centrales (25 % écartés de chaque côté)
static float trimmedMean(uint32_t* s, int n) {
  for (int i = 1; i < n; i++) {
    uint32_t k = s[i];
    int j = i - 1;
    while (j >= 0 && s[j] > k) { s[j + 1] = s[j]; j--; }
    s[j + 1] = k;
  }
  int lo = n / 4;
  int hi = n - lo;
  uint32_t sum = 0;
  for (int i = lo; i < hi; i++) sum += s[i];
  return (float)sum / (float)(hi - lo);
}

static float readBatteryVoltage() {
  analogReadResolution(12);
  analogSetPinAttenuation(BATTERY_PIN, ADC_11db);

  analogRead(BATTERY_PIN);   // lecture à blanc
  delay(5);

  uint32_t raw[BATTERY_SAMPLES];
  uint32_t mv[BATTERY_SAMPLES];
  for (int i = 0; i < BATTERY_SAMPLES; i++) {
    raw[i] = analogRead(BATTERY_PIN);
    mv[i]  = analogReadMilliVolts(BATTERY_PIN);
    delay(2);
  }

  g_rawAvg = trimmedMean(raw, BATTERY_SAMPLES);
  float mvAvg = trimmedMean(mv, BATTERY_SAMPLES);

  g_vRaw = g_rawAvg * BATTERY_RAW_K + BATTERY_RAW_C;
  g_vCal = mvAvg * BATTERY_DIVIDER / 1000.0f;

  return (BATTERY_ADC_MODE == 1) ? g_vCal : g_vRaw;
}

// Interpolation linéaire entre les points de la courbe (résultat de 0 à 100)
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

// À appeler le plus tôt possible après le réveil (avant WiFi et écran).
// Si on ne l'appelle pas, la première lecture déclenche la mesure.
void battery_measure() {
  if (g_battMeasured) return;

  float v = readBatteryVoltage();

  // Lissage entre réveils, sauf changement brutal (USB branché, batterie remplacée).
  // "!(x > 1.0f)" couvre aussi un NaN laissé dans la mémoire RTC (par exemple après un OTA).
  if (!(rtc_battVolt > 1.0f) || fabsf(v - rtc_battVolt) > 0.20f) {
    rtc_battVolt = v;
  } else {
    rtc_battVolt = 0.6f * rtc_battVolt + 0.4f * v;
  }

  g_battVolt = rtc_battVolt;
  g_battMeasured = true;

  Serial.printf("Battery : brut %.0f | V brut*K+C %.3f | V mV calibrés %.3f | utilisée %.3f (mode %d) -> %.0f %%\n",
                g_rawAvg, g_vRaw, g_vCal, g_battVolt, BATTERY_ADC_MODE, voltageToPercent(g_battVolt));
}

float batteryVoltage() {
  battery_measure();
  return g_battVolt;
}

// Pourcentage de 0 à 100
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