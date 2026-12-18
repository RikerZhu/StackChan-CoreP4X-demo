/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include "utils/motion/motion.h"

namespace m5 {
// Motion-only CoreP4X integration. Panel/Body.h owns power, touch and LEDs.
class M5StackChan_Class {
public:
    void beginMotion() { servo_init(); }
    stackchan::motion::Motion Motion;
private:
    void servo_init();
};
}
extern m5::M5StackChan_Class M5StackChan;
