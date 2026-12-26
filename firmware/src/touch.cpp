#include "touch.h"
#include <Arduino.h>
#include <Wire.h>
#include "config.h"

// We only need "is a finger down", so we read the FT6336U's touch count directly: a few lines
// beat a library dependency.
static std::function<void()> onTap, onLong;

static bool wasDown = false;
static uint32_t downAt = 0;
static bool longFired = false;
static const uint32_t LONG_MS = 800;
static const uint32_t DEBOUNCE_MS = 40;
static const int RELEASE_SAMPLES = 3;   // x 15 ms poll = 45 ms

static const uint8_t FT6336_ADDR = 0x38;
static const uint8_t REG_TOUCH_COUNT = 0x02;   // low 4 bits: fingers down, 0 to 2

static bool pressed() {
  Wire.beginTransmission(FT6336_ADDR);
  Wire.write(REG_TOUCH_COUNT);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(FT6336_ADDR, (uint8_t)1) != 1) return false;
  uint8_t fingers = Wire.read() & 0x0F;
  return fingers == 1 || fingers == 2;   // anything else is a bad read
}

void touch_init() {
  pinMode(TOUCH_RST, OUTPUT);
  digitalWrite(TOUCH_RST, LOW);
  delay(10);
  digitalWrite(TOUCH_RST, HIGH);
  delay(300);                            // the chip answers about 300 ms after reset
  Wire.begin(TOUCH_SDA, TOUCH_SCL, 400000);
  Wire.setTimeOut(10);                   // a stuck bus must not stall the screen
  Wire.beginTransmission(FT6336_ADDR);
  if (Wire.endTransmission() != 0) log_e("touch chip not answering");
}

void touch_set_tap(std::function<void()> cb) { onTap = cb; }
void touch_set_long_press(std::function<void()> cb) { onLong = cb; }

void touch_tick() {
  static uint32_t lastPoll = 0;
  uint32_t now = millis();
  if (now - lastPoll < 15) return;
  lastPoll = now;

  // a release needs RELEASE_SAMPLES consecutive "up" reads: one failed read mid-press
  // would otherwise register as release + new press = a double tap
  static int upCount = 0;
  bool raw = pressed();
  if (raw) upCount = 0; else if (upCount < RELEASE_SAMPLES) upCount++;
  bool down = raw || (wasDown && upCount < RELEASE_SAMPLES);
  if (down && !wasDown) {
    downAt = now;
    longFired = false;
  } else if (down && wasDown && !longFired && now - downAt > LONG_MS) {
    longFired = true;
    if (onLong) onLong();
  } else if (!down && wasDown) {
    uint32_t held = now - downAt;
    if (!longFired && held > DEBOUNCE_MS && onTap) onTap();
  }
  wasDown = down;
}
