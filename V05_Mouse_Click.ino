/*
  Scenario 4 - EMG Mouse | V05_Mouse_Click
  Historical milestone: 2026-12-16 12:17:55 UTC
  Same signal processing as V04, with switch-gated mouse click

  RECONSTRUCTION: based on recovered parameters and experiment history.
  Exact original sketch was not available for verbatim recovery.
  This file has not been verified on the original Arduino hardware.
  Use only with a staff-approved, electrically safe input circuit.
  During bench testing, disconnect all human electrodes.
*/
#include <Mouse.h>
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

const uint8_t blockSize = 20;
const uint8_t medianSize = 5;
float blockSum = 0.0f;
uint8_t blockCount = 0;
float recentBlocks[medianSize] = {0};
uint8_t medianIndex = 0;
bool medianInitialized = false;
float envelope = 0.0f;
bool blockClipped = false;
bool clipped = false;

float median5(const float* values) {
  float sorted[medianSize];
  for (uint8_t i = 0; i < medianSize; ++i) sorted[i] = values[i];
  for (uint8_t i = 1; i < medianSize; ++i) {
    const float key = sorted[i];
    int8_t j = i - 1;
    while (j >= 0 && sorted[j] > key) {
      sorted[j+1] = sorted[j];
      --j;
    }
    sorted[j+1] = key;
  }
  return sorted[medianSize / 2];
}

// Returns true once per block, when a new envelope estimate is available.
bool updateEnvelope(int raw) {
  const float centred = raw - baseline;
  const float y = filterNotch(centred);
  blockSum += fabs(y);
  ++blockCount;
  if (raw <= 5 || raw >= 1018) blockClipped = true;
  if (blockCount < blockSize) return false;

  const float blockMean = blockSum / blockSize;
  blockSum = 0.0f;
  blockCount = 0;
  clipped = blockClipped;
  blockClipped = false;

  if (!medianInitialized) {
    for (uint8_t i = 0; i < medianSize; ++i) recentBlocks[i] = blockMean;
    medianInitialized = true;
  }
  recentBlocks[medianIndex] = blockMean;
  medianIndex = (medianIndex + 1) % medianSize;
  const float clean = median5(recentBlocks);
  envelope += 0.1f * (clean - envelope);
  return true;
}

// Active-low enable switch. Keep open while preparing the computer.
const uint8_t switchPin = 2;
const float clickThreshold = 7.0f;
const float releaseThreshold = 5.5f;
bool clicked = true;

void updateMouse() {
  // Require a release after enabling; avoid events in a clipped block.
  if (digitalRead(switchPin) != LOW || clipped) {
    clicked = true;
    return;
  }
  if (envelope <= releaseThreshold) {
    clicked = false;
  } else if (envelope >= clickThreshold && !clicked) {
    Mouse.click(MOUSE_LEFT);
    clicked = true;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(switchPin, INPUT_PULLUP);
  calibrateBaseline();
  initNotch();
  Mouse.begin();
  nextSample = micros();
}

void loop() {
  if (!sampleDue()) return;
  const int raw = analogRead(emgPin);
  if (updateEnvelope(raw)) updateMouse();
  if (++printCounter >= 40) {
    printCounter = 0;
    Serial.print("Envelope:"); Serial.print(envelope, 2);
    Serial.print("\tClipped:"); Serial.println(clipped ? 1 : 0);
  }
}
