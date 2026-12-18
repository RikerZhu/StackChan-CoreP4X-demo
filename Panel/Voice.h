#pragma once
#include <atomic>
#include <M5Unified.h>
#include "Screen.h"

namespace voice {
constexpr int rate = 24000, samples = rate * 5, chunk = 960;
static_assert(samples % chunk == 0);
int16_t* pcm = nullptr;
std::atomic<int> written{0};
int analyzed = 0;
uint32_t started = 0;
int peaks[ui::bars] = {};

// Chain capture requests in the mic task. The renderer can only read completed chunks.
void captured(void*, void* data, size_t count) {
  int n = static_cast<int16_t*>(data) - pcm + count;
  if (n < samples && !M5.Mic.record(pcm + n, chunk, rate, false)) n = -1;
  written.store(n, std::memory_order_release);
}
void setPlaybackVolume() {
  M5.Speaker.setVolume(255);
  M5.Speaker.setAllChannelVolume(255);
}
void begin() {
  setPlaybackVolume();
  pcm = static_cast<int16_t*>(ps_malloc(sizeof(int16_t) * samples));
  M5.Mic.setBufferReleaseCallback(nullptr, captured);
}
bool record() {
  if (!pcm) return false;
  M5.Speaker.end();
  if (!M5.Mic.begin()) return false;
  written = 0;
  analyzed = 0;
  memset(peaks, 0, sizeof peaks);
  memset(ui::levels, 0, sizeof ui::levels);
  ui::saved = false;
  if (!M5.Mic.record(pcm, chunk, rate, false)) {
    M5.Mic.end();
    return false;
  }
  ui::mode = ui::Rec;
  started = millis();
  ui::progress = 0;
  return true;
}
bool play() {
  if (!ui::saved || !pcm) return false;
  if (!M5.Speaker.begin()) return false;
  setPlaybackVolume();
  if (!M5.Speaker.playRaw(pcm, samples, rate, false)) {
    M5.Speaker.end();
    return false;
  }
  started = millis();
  ui::mode = ui::Play;
  ui::progress = 0;
  return true;
}
void analyze(int n) {
  while (analyzed < n) {
    int bar = analyzed * ui::bars / samples;
    // Short fades at the clip boundaries prevent clicks on replay.
    int edge = min(analyzed, samples - 1 - analyzed);
    if (edge < 192) pcm[analyzed] = int(pcm[analyzed]) * edge / 192;
    int amp = abs(int(pcm[analyzed++]));
    if (amp > peaks[bar]) peaks[bar] = amp;
  }
  for (int i = 0; i < ui::bars; i++) ui::levels[i] = 1 + int(26 * log1pf(peaks[i] / 110.f) / 5.71f);
}
bool tick() {
  uint32_t age = millis() - started;
  if (ui::mode == ui::Rec) {
    int n = written.load(std::memory_order_acquire);
    if (n < 0 || age > 6500) {
      M5.Mic.end();
      ui::mode = ui::None;
      ui::progress = 0;
      return false;
    }
    analyze(n);
    ui::progress = n / (rate / 1000);
    if (n == samples) {
      M5.Mic.end();
      ui::mode = ui::None;
      ui::saved = true;
      Serial.printf("capture done %d samples in %lu ms\n", n, (unsigned long)age);
    }
  } else if (ui::mode == ui::Play) {
    ui::progress = age < 5000 ? age : 5000;
    if (!M5.Speaker.isPlaying() && age >= 5000) {
      Serial.printf("playback done %lu ms\n", (unsigned long)age);
      ui::mode = ui::None;
      ui::progress = 5000;
      return age > 4700 && age < 5400;
    }
    if (age > 6000) {
      M5.Speaker.end();
      ui::mode = ui::None;
      return false;
    }
  }
  return true;
}
}  // namespace voice
