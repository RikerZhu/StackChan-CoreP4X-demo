#include "../Panel/Screen.h"
#include <initializer_list>
#include <cassert>
#include <cstdio>
int main() {
  using namespace ui;
  static uint16_t fb[w * w];
  frame = fb;
  for (int i = 0; i < None; i++) {
    auto b = keys[i];
    assert(hit(b.x, b.y) == i);
    for (int dx : {-1, 1})
      for (int dy : {-1, 1}) assert(hit(b.x + dx * b.width / 2, b.y + dy * b.height / 2) == i);
  }
  assert(hit(240, 80) == None);
  assert(hit(73, 295) == None && hit(407, 295) == None);
  assert(hit(190, 175) == SetOrigin);
  assert(hit(290, 175) == ReturnHome);
  assert(hit(240, 175) == None);
  static_assert(lampStates == 6 && nextLamp(5) == 0 && nextLamp(0) == 1);
  for (int lamp : {0, 1}) {
    side[1 - lamp] = 3;
    side[lamp] = 0;
    for (int i = 1; i <= 12; i++) {
      side[lamp] = nextLamp(side[lamp]);
      assert(side[lamp] == i % 6 && side[1 - lamp] == 3);
    }
    side[1 - lamp] = 0;
  }
  assert(homeGlow(0) == 0 && homeGlow(400) == 255 && homeGlow(1050) == 255 && homeGlow(1900) == 0);
  int last = -1;
  for (unsigned t = 0; t <= homeDuration; t++) {
    int g = homeGlow(t);
    assert(g >= 0 && g <= 255 && abs(g - last) <= 1);
    assert(t <= 1050 ? g >= last : g <= last);
    last = g;
  }
  render();
  assert(fb[65 * w + 73] == rgb(rose));
  for (int i = 0; i <= 50; i++) {
    side[0] = i % 6;
    side[1] = (i + 2) % 6;
    mode = i > 25 ? Play : Rec;
    saved = i > 25;
    progress = i * 100;
    ripple = i * 64;
    pressed = Key(i % None);
    feedbackKey = i % 2 ? SetOrigin : ReturnHome;
    homeAge = i * homeDuration / 50;
    flash = 200;
    notice = i % 5 == 1 ? &glyph::LIMIT : nullptr;
    for (auto &level : levels) level = i % 28;
    render();
  }
  puts("Touch regions, colors and renderer OK");
}
