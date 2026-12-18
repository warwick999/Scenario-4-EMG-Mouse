#include <math.h>
#include <Mouse.h>

const int emgPin = A0;

// Mouse control settings
const int switchPin = 2;
const float clickThreshold = 7.0;
const float releaseThreshold = 5.5;

bool clicked = true;

// Sampling and filter settings
const float fs = 2000.0;
const float f0 = 50.0;
const float Q = 2.5;

const unsigned long samplePeriod = 500;

// Notch filter coefficients
float b0, b1, b2, a1, a2;
float x1 = 0, x2 = 0;
float y1 = 0, y2 = 0;

float baseline = 512;
float before = 0;
float envelope = 0;

// Block averaging
float blockSum = 0;
int blockCount = 0;

// Median filter
float history[5] = {0, 0, 0, 0, 0};
int historyIndex = 0;

unsigned long nextSample;
int printCount = 0;

bool clipped = false;
bool missed = false;

float medianFilter(float value) {
  history[historyIndex] = value;
  historyIndex = (historyIndex + 1) % 5;

  float sorted[5];

  for (int i = 0; i < 5; i++) {
    sorted[i] = history[i];
  }

  for (int i = 0; i < 4; i++) {
    for (int j = i + 1; j < 5; j++) {
      if (sorted[j] < sorted[i]) {
        float temp = sorted[i];
        sorted[i] = sorted[j];
        sorted[j] = temp;
      }
    }
  }

  return sorted[2];
}

void setup() {
  Serial.begin(115200);

  // Initialise mouse control
  pinMode(switchPin, INPUT_PULLUP);
  Mouse.begin();

  delay(2000);

  // Calibrate resting DC offset
  long sum = 0;

  for (int i = 0; i < 2000; i++) {
    sum += analogRead(emgPin);
    delayMicroseconds(500);
  }

  baseline = sum / 2000.0;

  // Calculate 50 Hz notch coefficients
  float w = 2.0 * PI * f0 / fs;
  float alpha = sin(w) / (2.0 * Q);

  b0 = 1.0 / (1.0 + alpha);
  b1 = -2.0 * cos(w) / (1.0 + alpha);
  b2 = b0;

  a1 = b1;
  a2 = (1.0 - alpha) / (1.0 + alpha);

  nextSample = micros();
}

void loop() {
  unsigned long now = micros();

  if ((long)(now - nextSample) < 0) {
    return;
  }

  // Maintain sampling frequency
  if (now - nextSample >= samplePeriod) {
    missed = true;
    nextSample = now;
  }

  nextSample += samplePeriod;

  // Read ADC
  int raw = analogRead(emgPin);

  // Monitor possible ADC clipping
  if (raw <= 5 || raw >= 1018) {
    clipped = true;
  }

  // Remove DC offset
  float x = raw - baseline;

  // 50 Hz notch filter
  float y = b0 * x + b1 * x1 + b2 * x2
            - a1 * y1 - a2 * y2;

  x2 = x1;
  x1 = x;

  y2 = y1;
  y1 = y;

  // Original signal envelope
  before += 0.005 * (fabs(x) - before);

  // Full-wave rectification
  float rectified = fabs(y);

  // Average every 20 samples (10 ms)
  blockSum += rectified;
  blockCount++;

  if (blockCount >= 20) {

    float blockMean = blockSum / 20.0;

    // Reject short isolated spikes
    float clean = medianFilter(blockMean);

    // Smooth the final envelope
    envelope += 0.1 * (clean - envelope);

    // Mouse click control
    if (digitalRead(switchPin) == LOW && !clipped) {

      if (envelope < releaseThreshold) {
        clicked = false;
      }

      if (envelope >= clickThreshold && !clicked) {
        Mouse.click(MOUSE_LEFT);
        clicked = true;
      }

    } else {
      clicked = true;
    }

    blockSum = 0;
    blockCount = 0;
  }

  // Display at approximately 50 Hz
  if (++printCount >= 40) {
    printCount = 0;

    if (Serial.availableForWrite() >= 56) {
      Serial.print("Before:");
      Serial.print(before);

      Serial.print("\tAfter:");
      Serial.print(envelope);

      Serial.print("\tClip:");
      Serial.print(clipped ? 1 : 0);

      Serial.print("\tMissed:");
      Serial.println(missed ? 1 : 0);

      clipped = false;
      missed = false;
    }
  }
}
