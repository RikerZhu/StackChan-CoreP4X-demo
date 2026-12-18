#include "../Panel/Screen.h"
#include <cstdio>
int main(int argc, char** argv) {
  static uint16_t pixels[480 * 480];
  ui::frame = pixels;
  if (argc > 1 && !strcmp(argv[1], "home")) {
    for (int ms = -320; ms < 2440; ms += 40) {
      ui::feedbackKey = ui::SetOrigin;
      ui::homeAge = ms < 0 ? ui::homeDuration : ms;
      ui::render();
      fwrite(pixels, sizeof(pixels), 1, stdout);
    }
    return 0;
  }
  if (argc > 1) {
    ui::side[0] = 3;
    ui::side[1] = 1;
    ui::ripple = atoi(argv[1]);
  }
  ui::render();
  printf("P6\n480 480\n255\n");
  for (auto p : pixels) {
    putchar((p >> 11) * 255 / 31);
    putchar((p >> 5 & 63) * 255 / 63);
    putchar((p & 31) * 255 / 31);
  }
}
