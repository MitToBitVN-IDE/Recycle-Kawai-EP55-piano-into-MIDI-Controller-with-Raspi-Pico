#include <Adafruit_TinyUSB.h>

Adafruit_USBD_MIDI usbMIDI;

#define NUM_ROWS 19
#define NUM_COLS 4
#define NUM_KEYS (NUM_ROWS * NUM_COLS)

const uint8_t D_pins[NUM_COLS] = {0, 1, 2, 3};
const uint8_t U_pins[NUM_COLS] = {4, 5, 6, 7};
const uint8_t K_pins[NUM_ROWS] = {
  8, 9, 10, 11, 12, 13, 14, 15, 16, 17,
  18, 19, 20, 21, 22, 23, 26, 27, 28
};

#define PEDAL_PIN 29

const uint8_t noteMap[NUM_KEYS] = {
  28,29,30,31, 32,33,34,35,
  36,37,38,39, 40,41,42,43,
  44,45,46,47, 48,49,50,51,
  52,53,54,55, 56,57,58,59,
  60,61,62,63, 64,65,66,67,
  68,69,70,71, 72,73,74,75,
  76,77,78,79, 80,81,82,83,
  84,85,86,87, 88,89,90,91,
  92,93,94,95, 96,97,98,99,
  100,101,102,103
};

#define MIN_DT_US 150
#define MAX_DT_US 30000
#define DEBOUNCE_US 100
#define TD_TIMEOUT_US 1000000
#define GAMMA 0.6

unsigned long tD[NUM_KEYS];
bool pressed[NUM_KEYS];
bool lastPedal = false;

static inline int dt_to_velocity(unsigned long dt) {
  if (dt <= MIN_DT_US) return 127;
  if (dt >= MAX_DT_US) return 1;
  double x = (double)(dt - MIN_DT_US) / (double)(MAX_DT_US - MIN_DT_US);
  if (x < 0) x = 0; if (x > 1) x = 1;
  double g = pow(x, GAMMA);
  int v = (int)round(127.0 * (1.0 - g));
  if (v < 1) v = 1;
  if (v > 127) v = 127;
  return v;
}

static inline void midi_note_on(uint8_t note, uint8_t vel) {
  uint8_t msg[3] = { 0x90, note, vel };
  usbMIDI.write(msg, 3);
}
static inline void midi_note_off(uint8_t note, uint8_t vel) {
  uint8_t msg[3] = { 0x80, note, vel };
  usbMIDI.write(msg, 3);
}
static inline void midi_cc(uint8_t cc, uint8_t val) {
  uint8_t msg[3] = { 0xB0, cc, val };
  usbMIDI.write(msg, 3);
}

void setup() {
  usbMIDI.begin();
  for (int i = 0; i < NUM_ROWS; ++i) pinMode(K_pins[i], INPUT_PULLUP);
  for (int i = 0; i < NUM_COLS; ++i) {
    pinMode(D_pins[i], OUTPUT); digitalWrite(D_pins[i], HIGH);
    pinMode(U_pins[i], OUTPUT); digitalWrite(U_pins[i], HIGH);
  }
  pinMode(PEDAL_PIN, INPUT_PULLUP);
  for (int i = 0; i < NUM_KEYS; ++i) { tD[i] = 0; pressed[i] = false; }
}

void loop() {
  unsigned long now = micros();
  for (int c = 0; c < NUM_COLS; ++c) {
    digitalWrite(D_pins[c], LOW);
    delayMicroseconds(6);
    for (int r = 0; r < NUM_ROWS; ++r) {
      int keyIndex = r * NUM_COLS + c;
      bool k_low = (digitalRead(K_pins[r]) == LOW);
      if (k_low) {
        if (tD[keyIndex] == 0) tD[keyIndex] = micros();
      }
    }
    digitalWrite(D_pins[c], HIGH);

    digitalWrite(U_pins[c], LOW);
    delayMicroseconds(6);
    for (int r = 0; r < NUM_ROWS; ++r) {
      int keyIndex = r * NUM_COLS + c;
      bool k_low = (digitalRead(K_pins[r]) == LOW);
      if (k_low) {
        if (tD[keyIndex] != 0 && !pressed[keyIndex]) {
          unsigned long dt = micros() - tD[keyIndex];
          if (dt < DEBOUNCE_US) dt = MIN_DT_US;
          uint8_t vel = (uint8_t)dt_to_velocity(dt);
          midi_note_on(noteMap[keyIndex], vel);
          pressed[keyIndex] = true;
        }
      } else {
        if (pressed[keyIndex]) {
          midi_note_off(noteMap[keyIndex], 0);
          pressed[keyIndex] = false;
          tD[keyIndex] = 0;
        } else {
          if (tD[keyIndex] != 0 && (micros() - tD[keyIndex]) > TD_TIMEOUT_US) tD[keyIndex] = 0;
        }
      }
    }
    digitalWrite(U_pins[c], HIGH);
  }
  bool pedal = !digitalRead(PEDAL_PIN);
  if (pedal != lastPedal) {
    midi_cc(64, pedal ? 127 : 0);
    lastPedal = pedal;
  }
  delay(1);
}
