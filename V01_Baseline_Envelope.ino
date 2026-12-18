/*
  Scenario 4 - EMG Mouse | V01_Baseline_Envelope
  Historical milestone: 2026-12-16 10:18:11 UTC
  Baseline subtraction, rectification and exponential smoothing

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

void setup() {
  Serial.begin(115200);
  calibrateBaseline();
  nextSample = micros();
}

float smoothed = 0.0f;

void loop() {
  if (!sampleDue()) return;
  const int raw = analogRead(emgPin);
  const float centred = raw - baseline;
  const float rectified = fabs(centred);
  smoothed = 0.01f * rectified + 0.99f * smoothed;

  if (++printCounter >= 40) {
    printCounter = 0;
    Serial.print("Raw:"); Serial.print(raw);
    Serial.print("\tRectified:"); Serial.print(rectified);
    Serial.print("\tEnvelope:"); Serial.println(smoothed);
  }
}
