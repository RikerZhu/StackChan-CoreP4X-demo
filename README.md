# StackChan CoreP4X Demo

A touchscreen controller for an M5Stack CoreP4X mounted on a StackChan Body. Move the head, save a home pose, control two independent lights, and record and replay a five-second voice clip.

<p align="center">
  <img src="docs/stackchan.png" width="640" alt="CoreP4X on a StackChan Body showing the waveform, home controls, lights and direction keys">
</p>

[Download the full 16 MB image](https://github.com/RikerZhu/StackChan-CoreP4X-demo/raw/refs/heads/main/firmware/StackChan-CoreP4X-demo-full.bin) · [SHA-256](firmware/SHA256SUMS) · [Build from source](#build-from-source)

## Controls

| Control | Action |
| --- | --- |
| Arrow keys | Step about 10° horizontally or 5° vertically. Travel limits and motor friction affect the actual movement. |
| Crosshair | Save the current yaw and pitch as home. The board retains both values across power cycles. |
| House | Move back to the saved pose. The controller checks both positions and releases torque. |
| LEFT and RIGHT | Cycle each bank of six LEDs independently through off, red, yellow, blue, white and green. |
| REC | Capture five seconds of mono 24 kHz audio. The waveform shows measured peaks. |
| PLAY | Replay the latest clip at maximum volume. The highlight follows playback. |
| Top touch pads | Trigger a 3.2-second wave of light across the screen. |

The two home buttons act on release. Slide off a button to cancel. A mint glow confirms success. A rose glow indicates a failed position check. The head stays in place at startup.

The latest recording lives in RAM. Recording again replaces it, and restarting clears it.

## Flash the full image

Use a CoreP4X with 16 MB flash and an ESP32-P4 revision 3 or later. The tested board is revision 3.2. Connect its USB programming port and replace `/dev/cu.usbmodem1401` below with your serial port.

**Back up the board first.** Writing the full image at `0x0` replaces all flash contents, including existing firmware, saved settings and the home pose. The image includes a bootloader, partition table and application.

With esptool 5.3.1, run these commands from the repository root.

```sh
PORT=/dev/cu.usbmodem1401
esptool --chip esp32p4 --port "$PORT" read-flash 0x0 0x1000000 "$HOME/corep4x-backup.bin"
(cd firmware && shasum -a 256 -c SHA256SUMS)
esptool --chip esp32p4 --port "$PORT" -b 921600 write-flash 0x0 firmware/StackChan-CoreP4X-demo-full.bin
```

For a graphical flasher, select ESP32-P4 and add the single full image at address `0x0`.

## Build from source

The tested toolchain uses Arduino CLI, Arduino-ESP32 3.3.11, M5Unified 0.2.23, M5GFX 0.2.30 and esptool 5.3.1. Install those versions before building. The project includes the [CoreP4X motion adaptation](vendor/M5StackChan/COREP4X.md) of StackChan-BSP 1.0.1 and the pre-rendered Montserrat glyphs.

```sh
./build.sh
PORT=/dev/cu.usbmodem1401 ./flash.sh
```

The build produces `build/StackChan-CoreP4X-demo-full.bin`. For subsequent updates on a device already using this layout, `flash.sh` writes the three components separately and preserves the calibration partition. Set `CLI` and `ESPTOOL` to override executable paths. Use the supplied build and flash scripts because this project has a custom application offset.

| Component | Flash address |
| --- | --- |
| Bootloader | `0x2000` |
| Partition table | `0x8000` |
| Factory app | `0x900000` |
| NVS | `0xF20000` |
| Core dump | `0xFF0000` |

Open USB serial at 115200 baud and send `?` to read the stored home pose, current angles, volume and panel state. The command does not move the head or record audio.

## Development

Run the renderer tests with `c++ -std=c++17 tools/check.cpp -o /tmp/stackchan-check && /tmp/stackchan-check`. On macOS, `bash tools/preview.sh` uses Clang, Python and Pillow to render the interface and confirmation animation.

See the [BSP notes and third-party licenses](vendor/M5StackChan/COREP4X.md) and the [Montserrat Open Font License](Montserrat-OFL.txt).
