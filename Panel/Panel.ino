#include <M5Unified.h>
#include "Body.h"
#include "Screen.h"
#include "Voice.h"
SET_LOOP_TASK_STACK_SIZE(16384);

namespace panel {
using namespace ui;
uint32_t strokes = 0, taps = 0;
uint32_t lastKey, lastNotice, waveStart, lastDraw, lastHead, lastContact;
bool dirty = true, waving = false, held = false;
uint32_t movement[2] = {};
bool moving[2] = {};
int pending[2] = {};
Key armed = None, requested = None;
uint32_t confirmedAt = 0;
void alert(const glyph::Mask& label) {
  notice = &label;
  lastNotice = millis();
  dirty = true;
}
void move(int axis, int dir) {
  if (moving[axis]) {
    pending[axis] = constrain(pending[axis] + dir, -3, 3);
    return;
  }
  if (!body::step(axis + 1, dir)) {
    alert(glyph::LIMIT);
    return;
  }
  moving[axis] = true;
  movement[axis] = millis();
}
void actuators(uint32_t now) {
  for (int i = 0; i < 2; i++) {
    if (moving[i] && now - movement[i] >= 350) {
      body::release(i + 1);
      moving[i] = false;
      if (pending[i]) {
        int dir = pending[i] > 0 ? 1 : -1;
        pending[i] -= dir;
        move(i, dir);
      }
    }
  }
}
void press(Key k) {
  if (k == None) return;
  if (requested != None && k >= SetOrigin) return;
  notice = nullptr;
  pressed = k;
  lastKey = millis();
  dirty = true;
  if (k == Rec && mode == None) {
    if (!voice::record()) alert(glyph::AUDIO);
  } else if (k == Play && mode == None) {
    if (!saved)
      alert(glyph::EMPTY);
    else if (!voice::play())
      alert(glyph::AUDIO);
  } else if (k == SetOrigin || k == ReturnHome) {
    feedbackKey = None;
    armed = k;
  } else if (k == LampL || k == LampR) {
    int s = k - LampL;
    body::color[s] = nextLamp(side[s]);
    if (body::lights())
      side[s] = body::color[s];
    else {
      body::color[s] = side[s];
      alert(glyph::CHECK);
    }
  } else if (k >= Right)
    move(k == Up || k == Down, (k == Up || k == Left) ? 1 : -1);
}
void finishHome() {
  if (requested == None || moving[0] || moving[1]) return;
  bool ok = false;
  if (requested == SetOrigin)
    ok = body::calibrate();
  else if (body::returning == body::ReturnState::Idle) {
    if (body::startReturn()) return;
  } else if (!body::finishReturn(ok))
    return;
  feedbackKey = requested;
  homeSuccess = ok;
  requested = None;
  confirmedAt = millis();
  dirty = true;
}
void homeTouch(Key key, bool released) {
  if (key != armed) armed = None;
  if (armed != None && released) {
    requested = armed;
    armed = None;
    dirty = true;
  }
}
void stroke() {
  ++strokes;
  waveStart = millis();
  waving = true;
  dirty = true;
}
void inputs(uint32_t now) {
  if (now - lastHead >= 18) {
    lastHead = now;
    if (body::touch()) {
      if (!held) stroke();
      held = true;
      lastContact = now;
    } else if (now - lastContact > 150)
      held = false;
  }
  if (M5.Touch.getCount() != 1) {
    armed = None;
    return;
  }
  const auto& p = M5.Touch.getDetail();
  Key key = hit(p.x, p.y);
  if (p.wasPressed()) {
    ++taps;
    press(key);
  }
  homeTouch(key, p.wasReleased());
}
void draw(uint32_t now) {
  if (!dirty || now - lastDraw < 30) return;
  lastDraw = now;
  if (waving && now - waveStart >= 3200) waving = false;
  ripple = waving ? int(now - waveStart) : -1;
  if (notice && now - lastNotice > 950) notice = nullptr;
  if (now - lastKey >= 320) pressed = None;
  flash = pressed == None ? 0 : int(220 * powf(1 - (now - lastKey) / 320.f, 2));
  if (now - confirmedAt >= homeDuration) feedbackKey = None;
  homeAge = feedbackKey != None ? now - confirmedAt : homeDuration;
  if (armed != None || requested != None) {
    pressed = armed != None ? armed : requested;
    flash = 80;
  }
  render();
  M5.Display.pushImage(0, 0, w, w, frame);
  dirty = feedbackKey != None || waving || notice || pressed != None || mode != None;
}
void report() {
  body::report();
  int quietest = 255;
  for (int ch = 0; ch < 8; ++ch) quietest = min(quietest, int(M5.Speaker.getChannelVolume(ch)));
  Serial.printf("volume=%d minChannelVolume=%d\n", M5.Speaker.getVolume(), quietest);
  Serial.printf("micIn=%d pcm=%d pixel=%04x taps=%lu strokes=%lu\n", M5.Mic.config().pin_data_in,
                !!voice::pcm, M5.Display.readPixel(73, 65), (unsigned long)taps, (unsigned long)strokes);
  Serial.printf("audio=%d saved=%d ms=%d LED=%d,%d wave=%d uptime=%lu\n", int(mode), saved, progress,
                side[0], side[1], ripple, (unsigned long)millis());
}
}  // namespace panel

void setup() {
  Serial.begin(115200);
  auto cfg = M5.config();
  cfg.fallback_board = m5::board_t::board_M5CoreP4X;
  cfg.internal_imu = false;
  M5.begin(cfg);
  M5.Display.setBrightness(0);
  M5.Display.setSwapBytes(true);
  ui::frame = static_cast<uint16_t*>(ps_malloc(480 * 480 * 2));
  if (!ui::frame || M5.Display.width() != 480 || M5.Display.height() != 480) {
    Serial.println("Display or PSRAM unavailable");
    while (true) delay(1000);
  }
  panel::draw(millis());
  M5.Display.setBrightness(159);
  voice::begin();
  body::begin();
  panel::report();
}

void loop() {
  M5.update();
  panel::actuators(millis());
  panel::inputs(millis());
  panel::finishHome();
  if (!voice::tick()) panel::alert(glyph::AUDIO);
  if (Serial.available() && Serial.read() == '?') panel::report();
  panel::draw(millis());
  delay(3);
}
