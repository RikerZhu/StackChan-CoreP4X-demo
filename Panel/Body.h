#pragma once
#include <M5Unified.h>
#include <driver/uart.h>
#include <M5StackChan.h>
#include <utils/settings/settings.h>

namespace body {
constexpr uint32_t hz = 100000;
constexpr uint8_t head = 0x68;
uint8_t io = 0x6f;
bool hasHead = false, hasIO = false;
constexpr uint16_t led[] = {0, 0x9207, 0x9363, 0x2292, 0x738d, 0x2348};
uint8_t color[2] = {};

// Half-duplex SCS bus on M-Bus pins 21/22. No EEPROM writes.
constexpr auto bus = UART_NUM_1;
void send(uint8_t id, uint8_t op, const uint8_t *p, int n) {
  uint8_t packet[16] = {255, 255, id, uint8_t(n + 2), op};
  memcpy(packet + 5, p, n);
  uint8_t sum = 0;
  for (int i = 2; i < 5 + n; i++) sum += packet[i];
  packet[5 + n] = ~sum;
  uart_flush_input(bus);
  uart_write_bytes(bus, packet, n + 6);
  uart_wait_tx_done(bus, pdMS_TO_TICKS(10));
}
int readWord(uint8_t id, uint8_t reg) {
  for (int tries = 0; tries < 3; tries++) {
    uint8_t q[] = {reg, 2}, reply[24];
    send(id, 2, q, 2);
    delayMicroseconds(950);
    int n = uart_read_bytes(bus, reply, sizeof reply, 0);
    for (int i = 0; i + 8 <= n; i++) {
      auto r = reply + i;
      if (r[0] != 255 || r[1] != 255 || r[2] != id || r[3] != 4 || r[4] != 0) continue;
      uint8_t sum = 0;
      for (int j = 2; j < 8; j++) sum += r[j];
      if (sum == 255) return r[5] * 256 + r[6];
    }
    delay(2);
  }
  return -1;
}
void release(int id) {
  uint8_t stop[] = {40, 0};
  send(id, 3, stop, 2);
}
bool step(int id, int sign) {
  if (!hasIO) return false;
  int pos = readWord(id, 56);
  if (pos < 0 || pos > 1023) return false;
  // Stay within the measured yaw endpoints and a conservative pitch range.
  int low = id == 1 ? 24 : 620, high = id == 1 ? 1000 : 860;
  int target = pos + sign * (id == 1 ? 32 : 16);
  if ((sign < 0 && pos <= low) || (sign > 0 && pos >= high)) return false;
  target = sign > 0 ? min(target, high) : max(target, low);
  uint8_t move[] = {42, uint8_t(target >> 8), uint8_t(target), 0, 210, 0, 0};
  send(id, 3, move, sizeof move);
  Serial.printf("axis=%d from=%d to=%d\n", id, pos, target);
  return true;
}
bool lights() {
  if (!hasIO) return false;
  bool ok = true;
  for (int i = 0; i < 12; i++) {
    uint16_t c = led[color[i / 6]];
    uint8_t data[] = {uint8_t(c), uint8_t(c >> 8)};
    ok &= M5.In_I2C.writeRegister(io, 0x30 + 2 * i, data, 2, hz);
  }
  return M5.In_I2C.writeRegister8(io, 0x24, 0x40 | 12, hz) && ok;
}
bool touch() {
  uint8_t v = 0;
  return hasHead && M5.In_I2C.readRegister(head, 0x10, &v, 1, hz) && (v & 63);
}
bool calibrate() {
  if (!hasIO) return false;
  // Reject missing feedback and positions the BSP would discard at boot.
  for (int id : {1, 2}) {
    int position = readWord(id, 56);
    if (position < 0 || position > 1000) return false;
  }
  // StackChan-BSP 1.0.1 HomeCalibration. The API spelling is intentional.
  M5StackChan.Motion.setCurrentPostionAsHome();
  Settings stored("servo", false);
  int values[] = {stored.GetInt("zero_pos_1", -1), stored.GetInt("zero_pos_2", -1)};
  for (int i = 0; i < 2; i++) {
    int observed = readWord(i + 1, 56);
    if (values[i] < 0 || values[i] > 1000 || observed < 0 || abs(observed - values[i]) > 4) return false;
  }
  Serial.printf("HOME SET yaw=%d pitch=%d\n", values[0], values[1]);
  return true;
}
// Keep the panel's relative steps and the BSP animation off the UART at the same time.
enum class ReturnState { Idle, Approach, Seeking };
ReturnState returning = ReturnState::Idle;
int destination[2];
uint32_t since = 0, lastPoll = 0, stillSince = 0, approachMs = 0;
void seekOrigin() {
  M5StackChan.Motion.goHome(450);
  returning = ReturnState::Seeking;
  since = lastPoll = millis();
  stillSince = 0;
}
bool startReturn() {
  if (!hasIO) return false;
  Settings stored("servo", false);
  destination[0] = stored.GetInt("zero_pos_1", -1);
  destination[1] = stored.GetInt("zero_pos_2", -1);
  int pos[] = {readWord(1, 56), readWord(2, 56)};
  for (int i = 0; i < 2; i++) {
    if (pos[i] < 0 || pos[i] > 1023 || destination[i] < 20 || destination[i] > 1000) return false;
  }
  // The BSP clamps negative pitch and large yaw offsets. Approach slowly
  // before the final goHome() so these starting positions cannot cause a jump.
  approachMs = 0;
  for (int i = 0; i < 2; i++) {
    int delta = pos[i] - destination[i];
    int remaining = constrain(delta, (i == 1 ? -8 : -80), 80);
    if (remaining == delta) continue;
    int target = destination[i] + remaining;
    int duration = 180 + abs(delta - remaining) * 4;
    uint8_t cmd[] = {
        42, uint8_t(target >> 8), uint8_t(target), uint8_t(duration >> 8), uint8_t(duration), 0, 0};
    send(i + 1, 3, cmd, sizeof cmd);
    approachMs = max(approachMs, uint32_t(duration + 100));
  }
  if (approachMs) {
    returning = ReturnState::Approach;
    since = millis();
  } else
    seekOrigin();
  return true;
}
bool finishReturn(bool &ok) {
  uint32_t now = millis();
  if (returning == ReturnState::Approach) {
    if (now - since < approachMs) return false;
    int yaw = readWord(1, 56), pitch = readWord(2, 56);
    if (yaw >= 0 && pitch >= 0 && abs(yaw - destination[0]) <= 105 && pitch >= destination[1] - 22 &&
        pitch <= destination[1] + 105) {
      seekOrigin();
      return false;
    }
  } else if (returning == ReturnState::Seeking) {
    if (now - lastPoll < 60) return false;
    lastPoll = now;
    if (now - since < 3200) {
      if (M5StackChan.Motion.isMoving()) {
        stillSince = 0;
        return false;
      }
      if (!stillSince) stillSince = now;
      if (now - stillSince < 160) return false;
    }
  } else
    return false;
  M5StackChan.Motion.setTorqueEnabled(false);
  returning = ReturnState::Idle;
  int yaw = readWord(1, 56), pitch = readWord(2, 56);
  ok = abs(yaw - destination[0]) <= 9 && abs(pitch - destination[1]) <= 9;
  Serial.printf("return target=%d,%d actual=%d,%d ok=%d\n", destination[0], destination[1], yaw, pitch, ok);
  return true;
}
void report() {
  if (returning != ReturnState::Idle) {
    Serial.println("Returning");
    return;
  }
  if (hasIO) {
    Settings stored("servo", false);
    auto angles = M5StackChan.Motion.getCurrentAngles();
    Serial.printf("BSP home=%d,%d angle_ddeg=%d,%d\n", stored.GetInt("zero_pos_1", -1),
                  stored.GetInt("zero_pos_2", -1), int(angles.x), int(angles.y));
  }
  Serial.printf("board=%d LCD=%dx%d touch=%d PSRAM=%u mic=%d spk=%d body=%02x v=%d head=%d sense=%d\n",
                int(M5.getBoard()), M5.Display.width(), M5.Display.height(), !!M5.Display.touch(),
                ESP.getPsramSize(), M5.Mic.isEnabled(), M5.Speaker.isEnabled(), io,
                hasIO ? M5.In_I2C.readRegister8(io, 2, hz) : 0, hasHead, touch());
  if (hasIO)
    for (int id : {1, 2})
      Serial.printf("axis %d pos=%d min=%d max=%d torque=%d\n", id, readWord(id, 56), readWord(id, 9),
                    readWord(id, 11), readWord(id, 40) >> 8);
}
void begin() {
  auto &i = M5.In_I2C;
  for (int k = 0; k < 8 && !i.scanID(io); k++) delay(100);
  if (!i.scanID(io) && i.scanID(0x71)) io = 0x71;
  hasHead = i.scanID(head);
  if (hasHead) {
    for (int r = 10; r <= 15; r++) i.writeRegister8(head, r, 0, hz);
    i.writeRegister8(head, 9, 15, hz);
    i.writeRegister8(head, 9, 7, hz);
    i.writeRegister8(head, 8, 0x22, hz);
    for (int r = 2; r <= 6; r++) i.writeRegister8(head, r, 0xcc, hz);
  }
  uint8_t version = 0;
  hasIO = i.readRegister(io, 2, &version, 1, hz) && version && version != 255;
  if (!hasIO) return;
  i.bitOn(io, 3, 1, hz);
  i.bitOff(io, 11, 1, hz);
  i.bitOn(io, 9, 1, hz);
  i.bitOn(io, 5, 1, hz);
  i.bitOn(io, 4, 32, hz);
  i.bitOff(io, 12, 32, hz);
  i.bitOn(io, 10, 32, hz);
  i.bitOff(io, 20, 32, hz);
  i.writeRegister8(io, 0x24, 12, hz);
  delay(800);
  lights();
  M5StackChan.beginMotion();
  // The panel already releases each axis after a 350 ms step. Keep the BSP's
  // background task from polling the UART in parallel with relative steps.
  M5StackChan.Motion.setAutoTorqueReleaseEnabled(false);
}
}  // namespace body
