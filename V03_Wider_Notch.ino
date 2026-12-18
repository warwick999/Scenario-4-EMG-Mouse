/*
  Scenario 4 - EMG Mouse | V03_Wider_Notch
  Historical milestone: 2026-12-16 11:15:36 UTC
  Wider notch, Q = 2.5, faster envelope smoothing

  RECONSTRUCTION: based on recovered parameters and experiment history.
  Exact original sketch was not available for verbatim recovery.
  This file has not been verified on the original Arduino hardware.
  Use only with a staff-approved, electrically safe input circuit.
  During bench testing, disconnect all human electrodes.
*/
#include <Arduino.h>
#include <math.h>

const uint8_t emgPin = A0;
const uint16_t fs = 2000;
const uint32_t samplePeriod = 500;  // microseconds
const uint16_t calibrationSamples = 2000;
float baseline = 0.0f;
uint32_t nextSample = 0;
uint8_t printCounter = 0;

void calibrateBaseline() {
  unsigned long sum = 0;
  for (uint16_t i = 0; i < calibrationSamples; ++i) {
    sum += analogRead(emgPin);
    delayMicroseconds(samplePeriod);
  }
  baseline = (float)sum / calibrationSamples;
}

// Nominal 2 kHz schedule. Skip an overdue interval after USB/serial delays.
bool sampleDue() {
  const uint32_t now = micros();
  if ((int32_t)(now - nextSample) < 0) return false;
  nextSample += samplePeriod;
  if ((int32_t)(now - nextSample) >= 0) {
    nextSample = now + samplePeriod;
  }
  return true;
}

const float f0 = 50.0f;
const float Q = 2.5f;
float b0, b1, b2, a1, a2;
float inPrev1 = 0.0f, inPrev2 = 0.0f, outPrev1 = 0.0f, outPrev2 = 0.0f;

void initNotch() {
  const float w = 2.0f * PI * f0 / fs;
  const float alpha = sin(w) / (2.0f * Q);
  const float a0 = 1.0f + alpha;
  b0 = 1.0f / a0;
  b1 = -2.0f * cos(w) / a0;
  b2 = b0;
  a1 = b1;
  a2 = (1.0f - alpha) / a0;
}

float filterNotch(float x) {
  const float y = b0*x + b1*inPrev1 + b2*inPrev2 - a1*outPrev1 - a2*outPrev2;
  inPrev2 = inPrev1;
  inPrev1 = x;
  outPrev2 = outPrev1;
  outPrev1 = y;
  return y;
}

void setup() {
  Serial.begin(115200);
  calibrateBaseline();
  initNotch();
  nextSample = micros();
}

float smoothed = 0.0f;

void loop() {
  if (!sampleDue()) return;
  const int raw = analogRead(emgPin);
  const float centred = raw - baseline;
  const float y = filterNotch(centred);
  const float rectified = fabs(y);
  smoothed = 0.03f * rectified + 0.97f * smoothed;

  if (++printCounter >= 40) {
    printCounter = 0;
    Serial.print("Before:"); Serial.print(centred);
    Serial.print("\tAfter:"); Serial.print(y);
    Serial.print("\tEnvelope:"); Serial.println(smoothed);
  }
}
