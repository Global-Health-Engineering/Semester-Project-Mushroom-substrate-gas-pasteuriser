// ================================================================
//  Biogas Mushroom Substrate Pasteuriser — Sensor Monitor
//
//  Wiring:
//   MAX6675 TC1 : GND→GND  VCC→5V  SCK→D13  CS→D10  SO→D12
//   MAX6675 TC2 : GND→GND  VCC→5V  SCK→D13  CS→D9   SO→D12
//   PT1000      : 5V──[1kΩ]──A1──[PT1000 red wire]──GND
//   Pressure    : Red→5V  Black→GND  Yellow→A0
//
//  Required library: MAX6675 by Adafruit (Library Manager)
// ================================================================

#include <max6675.h>

// ── MAX6675: shared SCK + SO, separate CS ────────────────────
MAX6675 tc1(13, 10, 12);   // SCK, CS, SO  — thermocouple 1
MAX6675 tc2(13,  9, 12);   // SCK, CS, SO  — thermocouple 2



const uint8_t PIN_PT  = A1;
const uint8_t PIN_PT2 = A2;   // burning chamber PT1000
const float   RREF    = 989.0f;
const float   R0      = 1000.0f;
const uint8_t PIN_ALARM = 6;
const float TEMP_TARGET  = 70.0f;
const float PRESSURE_MAX =  1.5f;

float readPT1000() {
  int raw = analogRead(PIN_PT);
  if (raw <= 1 || raw >= 1022) return NAN;
  float v   = raw * (5.0f / 1023.0f);
  float res = RREF * v / (5.0f - v);
  const float A =  3.9083e-3f;
  const float B = -5.775e-7f;
  float disc = A * A - 4.0f * B * (1.0f - res / R0);
  if (disc < 0.0f) return NAN;
  return (-A + sqrtf(disc)) / (2.0f * B);
}
float readPT1000_2() {
  int raw = analogRead(PIN_PT2);
  if (raw <= 1 || raw >= 1022) return NAN;
  float v   = raw * (5.0f / 1023.0f);
  float res = RREF * v / (5.0f - v);
  const float A =  3.9083e-3f;
  const float B = -5.775e-7f;
  float disc = A * A - 4.0f * B * (1.0f - res / R0);
  if (disc < 0.0f) return NAN;
  return (-A + sqrtf(disc)) / (2.0f * B);
}

// ── Pressure sensor ──────────────────────────────────────────
const uint8_t PIN_P   = A0;
const float   P_V_MIN = 0.50f;
const float   P_V_MAX = 4.50f;
const float   P_RANGE = 12.0f;
const float   P_ATMO  =  1.0f;

float readPressure() {
  float v = analogRead(PIN_P) * (5.0f / 1023.0f);
  float p = (v - P_V_MIN) * P_RANGE / (P_V_MAX - P_V_MIN);
  return max(0.0f, p) + P_ATMO;
}

// ── Helpers ──────────────────────────────────────────────────
void printTime() {
  unsigned long s = millis() / 1000UL;
  int m = s / 60, sec = s % 60;
  Serial.print('[');
  if (m   < 10) Serial.print('0'); Serial.print(m);
  Serial.print(':');
  if (sec < 10) Serial.print('0'); Serial.print(sec);
  Serial.print(F("] "));
}

// ── Setup ────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  pinMode(PIN_ALARM, OUTPUT);
  digitalWrite(PIN_ALARM, LOW);
  while (!Serial);
  delay(500);
Serial.println(F("time_s,TC1_C,TC2_C,PT_substrate_C,PT_chamber_C,P_bar,alarm"));
}

// ── Main loop ────────────────────────────────────────────────
void loop() {
  float T1  = tc1.readCelsius();
  float T2  = tc2.readCelsius();
  float P   = readPressure();
  float Tpt = readPT1000();
  float Tpt2 = readPT1000_2();   // burning chamber


  // ── Alarm logic ──────────────────────────────────────────
  bool alarmActive = false;
  if (!isnan(Tpt) && Tpt >= TEMP_TARGET) {
    alarmActive = true;
    Serial.println(F("*** ALARM: Substrate reached 70 C — reduce gas flow!"));
  }

  if (P >= PRESSURE_MAX) {
    alarmActive = true;
    
  }

  digitalWrite(PIN_ALARM, alarmActive ? HIGH : LOW);

  // ── Serial log ───────────────────────────────────────────
unsigned long t = millis() / 1000UL;
  Serial.print(t);           Serial.print(F(","));
isnan(T1) ? Serial.print(F("0.0")) : Serial.print(T1, 1); Serial.print(F(","));
isnan(T2) ? Serial.print(F("0.0")) : Serial.print(T2, 1); Serial.print(F(","));
  isnan(Tpt)  ? Serial.print(F("---")) : Serial.print(Tpt,  1);
                              Serial.print(F(","));
  isnan(Tpt2) ? Serial.print(F("---")) : Serial.print(Tpt2, 1);
                              Serial.print(F(","));
  Serial.print(P, 3); Serial.print(F(","));
Serial.println(alarmActive ? F("ALARM") : F(""));;



  delay(5000);

}

