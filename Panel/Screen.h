#pragma once
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "Glyphs.h"

#if defined(ARDUINO_ARCH_ESP32)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif
namespace ui {
using Color = uint32_t;
constexpr Color ice = 0xdfe7f0, mist = 0x97a9c2, mint = 0xa2e6cf, rose = 0xf3a1a6;
constexpr Color swatch[] = {0xb6c1d0, rose, 0xf2d290, 0x93bbef, 0xf3f0e9, mint};
constexpr int w = 480, bars = 41;
enum Key { Rec, Play, LampL, LampR, SetOrigin, ReturnHome, Right, Up, Left, Down, None };
struct Rect {
  int x, y, width, height, r;
};
constexpr Rect keys[] = {{73, 77, 100, 102, 26},   {407, 77, 100, 102, 26},  {73, 225, 104, 108, 26},
                         {407, 225, 104, 108, 26}, {190, 175, 84, 60, 20},   {290, 175, 84, 60, 20},
                         {379, 400, 124, 110, 28}, {240, 274, 124, 110, 28}, {101, 400, 124, 110, 28},
                         {240, 400, 124, 110, 28}};
static_assert(sizeof(keys) / sizeof(Rect) == None);
Key hit(int x, int y) {
  for (int k = 0; k < None; k++) {
    auto b = keys[k];
    if (abs(x - b.x) <= b.width / 2 + 6 && abs(y - b.y) <= b.height / 2 + 6) return Key(k);
  }
  return None;
}
uint16_t* frame = nullptr;
uint8_t side[2] = {};
int ripple = -1, levels[bars] = {}, progress = 0;
Key pressed = None, mode = None;
int flash = 0;
bool saved = false;
constexpr unsigned homeDuration = 1900;
unsigned homeAge = homeDuration;
Key feedbackKey = None;
bool homeSuccess = true;
constexpr int lampStates = sizeof(swatch) / sizeof(swatch[0]);
constexpr uint8_t nextLamp(uint8_t color) { return (color + 1) % lampStates; }
inline int ease(float t) {
  if (t <= 0) return 0;
  if (t >= 1) return 255;
  return int(255 * t * t * (3 - 2 * t) + .5f);
}
int homeGlow(unsigned age) {
  if (age >= homeDuration) return 0;
  if (age < 400) return ease(age / 400.f);
  return ease((homeDuration - age) / 850.f);
}
const glyph::Mask* notice = nullptr;
inline int clamp8(int a) { return a < 0 ? 0 : a > 255 ? 255 : a; }
inline Color mix(Color a, Color b, int v) {
  uint32_t f = v + (v >> 7);
  return (((a & 0xff00ff) * (256 - f) + (b & 0xff00ff) * f) & 0xff00ff00) >> 8 |
         (((a & 0xff00) * (256 - f) + (b & 0xff00) * f) & 0xff0000) >> 8;
}
inline uint16_t rgb(Color c) { return ((c >> 8) & 0xf800) | ((c >> 5) & 0x7e0) | ((c >> 3) & 31); }
inline void dot(int x, int y, Color col, int opacity) {
  auto& p = frame[y * w + x];
  Color b = ((p & 0xf800) << 8) | ((p & 0x7e0) << 5) | ((p & 31) << 3);
  p = rgb(mix(b | (b >> 5 & 0x070007) | (b >> 6 & 0x300), col, clamp8(opacity)));
}
void icon(const glyph::Mask& m, int x, int y, Color c, int opacity = 255) {
  const auto* p = m.pixels;
  for (int j = 0; j < m.h; j++)
    for (int i = 0; i < m.w; i++) {
      int a = *p++;
      if (a) dot(x + i - m.w / 2, y + j - m.h / 2, c, a * opacity / 255);
    }
}
void disc(int x, int y, float r, Color c) {
  int n = int(r + 1);
  for (int j = -n; j <= n; j++)
    for (int i = -n; i <= n; i++) {
      float d = r + .5f - sqrtf(i * i + j * j);
      if (d > 0) dot(x + i, y + j, c, int(d * 255));
    }
}
void keycap(Rect b, Color accent, int strength) {
  int a = b.width / 2, h = b.height / 2;
  for (int j = -h; j <= h; j++) {
    int v = abs(j) - h + b.r;
    Color edge = mix(0x566271, 0x313944, (j + h) * 255 / (2 * h));
    edge = mix(edge, accent, strength);
    for (int i = -a; i <= a; i++) {
      int u = abs(i) - a + b.r;
      if (!strength && u == 0 && v < b.r - 2 && i < 0) {
        i = a - b.r;
        continue;
      }
      float dist = b.r - (u > 0 && v > 0 ? sqrtf(u * u + v * v) : float(u > v ? u : v));
      if (dist < -.5f) continue;
      if (strength && dist > .5f) dot(b.x + i, b.y + j, accent, strength / 6);
      float aa = 1.2f - fabsf(dist - .45f);
      if (aa > 0) dot(b.x + i, b.y + j, edge, int(aa * 255));
    }
  }
}
// A travelling double crest. Precompute the falloff to keep the inner loop integer-only.
void aurora(float t) {
  static uint8_t glow[480];
  if (!glow[0])
    for (int i = 0; i < 480; i++)
      glow[i] = int(104 * expf(-i * i / 9400.f) + 72 * expf(-i * i / 580.f) + 41 * expf(-i * i / 22.f));
  int fade = clamp8(int(255 * fminf(1, fminf(t * 3.6f, (1 - t) * 2.2f))));
  static int y1[w], y2[w];
  static Color a[w], b[w];
  for (int x = 0; x < w; x += 2) {
    float u = x * .009f - 6.283185f * t;
    y1[x] = int(345 - 210 * t + 56 * sinf(u) + 15 * sinf(2 * u + t * 4));
    y2[x] = int(303 - 110 * t + 69 * sinf(u + 1.5f));
    a[x] = mix(0x9470c9, 0x43cabb, int(127 + 127 * sinf(u + t * 2)));
    b[x] = mix(0x477cba, 0xce7593, int(127 + 127 * cosf(u - 1)));
  }
  // Shade one sample per 2x2 group. Dither the four RGB565 values separately.
  for (int y = 0; y < w; y += 2) {
    uint32_t* row = reinterpret_cast<uint32_t*>(frame + y * w);
    for (int x = 0; x < w; x += 2) {
      int k = glow[abs(y - y1[x])], l = glow[abs(y - y2[x])];
      int alpha = (k * fade) >> 8, beta = (l * fade) >> 9;
      Color c = mix(0, a[x], alpha) + mix(0, b[x], (beta * (255 - alpha / 2)) >> 8);
      c += ((x ^ y) & 2) ? 0x10001 : 0;
      row[x / 2] = rgb(c) | (uint32_t(rgb(c + 0x040204)) << 16);
      row[(x + w) / 2] = rgb(c + 0x060306) | (uint32_t(rgb(c + 0x020102)) << 16);
    }
  }
}
void timer() {
  if (notice) {
    icon(*notice, 240, 109, rose);
    return;
  }
  auto n = [](int number, int x, int y, Color c) { icon(glyph::numbers[number], x, y, c); };
  Color c = mode == Rec ? rose : mode == Play ? mint : ice;
  int deci = progress / 100;
  n(deci / 10, 193, 109, c);
  n(10, 202, 114, c);
  n(deci % 10, 211, 109, c);
  n(11, 223, 111, c);
  n(12, 240, 109, 0x75859e);
  n(5, 257, 109, mist);
  n(10, 266, 114, mist);
  n(0, 275, 109, mist);
  n(11, 287, 111, mist);
}
void waveform() {
  for (int i = 0; i < bars; i++) {
    int x = 140 + i * 5;
    float u = float(i) / 40;
    Color c = mix(0xb0a1d5, 0x8dd8ca, int(255 * u));
    int height = levels[i];
    if (!saved && mode != Rec) {
      float a = (i - 18) * .112f, b = (i - 30) * .18f;
      height = 2 + int((18 * expf(-a * a) + 10 * expf(-b * b)) * (.56f + .44f * cosf(1.55f * i)));
      c = mix(0, c, 190);
    } else if (mode != None) {
      c = progress * 40 >= 5000 * i ? (mode == Rec ? rose : mint) : mix(0, c, 95);
    }
    for (int j = -height; j <= height; j++) {
      int opacity = abs(j) == height ? 136 : 255;
      for (int dx = -1; dx <= 1; dx++) dot(x + dx, 64 + j, c, dx ? opacity * 3 / 4 : opacity);
    }
  }
}
// Soft inner and outer bloom around the existing rounded rectangle.
void bloom(Rect b, int level, Color tint) {
  if (!level) return;
  const int halfW = b.width / 2, halfH = b.height / 2;
  for (int y = -halfH - 12; y <= halfH + 12; y++) {
    for (int x = -halfW - 12; x <= halfW + 12; x++) {
      int dx = abs(x) - halfW + b.r, dy = abs(y) - halfH + b.r;
      float dist = fabsf(b.r - (dx > 0 && dy > 0 ? sqrtf(dx * dx + dy * dy) : float(dx > dy ? dx : dy)));
      if (dist >= 12) continue;
      float weight = 1 - dist / 12.f;
      dot(b.x + x, b.y + y, tint, int(level * .23f * weight * weight));
    }
  }
}
void render() {
  if (ripple >= 0)
    aurora(ripple / 3200.f);
  else
    memset(frame, 0, 2 * w * w);
  constexpr glyph::Mask arrows[] = {glyph::arrow0, glyph::arrow1, glyph::arrow2, glyph::arrow3};
  for (int i = 0; i < None; i++) {
    auto b = keys[i];
    int x = b.x, y = b.y;
    int strength = mode == i ? 190 : pressed == i ? flash : 0;
    Color accent = i == Rec ? rose : i == Play ? mint : ice;
    if (i == LampL || i == LampR) accent = swatch[side[i - LampL]];
    int glow = i == feedbackKey ? homeGlow(homeAge) : 0;
    if (i == feedbackKey && homeAge < homeDuration) {
      strength = glow * 190 / 255;
      accent = homeSuccess ? mint : rose;
      bloom(b, glow, accent);
    }
    keycap(b, accent, strength);
    if (i >= Right) {
      icon(arrows[i - Right], x, y, ice);
    } else if (i == SetOrigin || i == ReturnHome) {
      icon(i == SetOrigin ? glyph::target : glyph::house, x, y, mix(ice, accent, glow));
    } else if (i <= Play) {
      icon(i == Rec ? glyph::record : glyph::play, x, y - 12, accent);
      icon(i == Rec ? glyph::REC : glyph::PLAY, x, y + 23, ice);
    } else {
      icon(glyph::sun, x, y - 21, accent);
      icon(i == LampL ? glyph::LEFT : glyph::RIGHT, x, y + 13, ice);
      icon(glyph::OFF, x - 27, y + 34, side[i - LampL] == 0 ? ice : 0x727e90);
      for (int j = 1; j < lampStates; j++) {
        bool selected = side[i - LampL] == j;
        disc(x + 14 + (j - 3) * 11, y + 34, selected ? 4.2f : 2.5f,
             mix(0, swatch[j], selected ? 255 : 151));
      }
    }
  }
  waveform();
  timer();
}
}  // namespace ui
#if defined(ARDUINO_ARCH_ESP32)
#pragma GCC pop_options
#endif
