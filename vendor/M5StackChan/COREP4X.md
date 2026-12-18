# StackChan-BSP 1.0.1 motion integration

Source is the installed M5Stack Arduino library version 1.0.1 from [StackChan-BSP](https://github.com/m5stack/StackChan-BSP). This project-local copy is for CoreP4X only. The system installation is unchanged.

* The panel initializes M5Unified, the body expander, LEDs and head sensor. Only the motion subset of the BSP is included. The older PY32 IO driver uses an incompatible M5Unified interface.
* The entry point beginMotion() calls servo_init(). UART1 uses GPIO39 TX and GPIO12 RX with UART_SCLK_DEFAULT on ESP32-P4. The SCSerial.cpp clock selection is adapted for this chip.
* ScsServo::update only advances explicit BSP motion targets. This prevents startup animation and idle bus polling from colliding with the panel's existing relative step and release code.
* The HomeCalibration call, Motion::setCurrentPostionAsHome, ScsServo::setCurrentAngleAsZero, the NVS settings implementation and the boot-time zero loading code are unchanged. The panel uses the BSP's two signed integer keys zero_pos_1 and zero_pos_2 in the servo namespace.
* The panel calls the original Motion::goHome for both axes. Explicit torque release cancels any pending animation writes so the timeout cannot restart the motors.
* The original licenses are included in LICENSE, src/utils/uitk/LICENSE and src/drivers/SCServo_lib/LICENSE.txt.
