#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
cli="${CLI:-arduino-cli}"
if ! command -v "$cli" >/dev/null && [[ -z "${CLI:-}" ]]; then
  cli="/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"
fi
board="esp32:esp32:esp32p4:ChipVariant=postv3,PSRAM=enabled,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,USBMode=hwcdc,CDCOnBoot=cdc"
flags="-ffile-prefix-map=$HOME=~"
"$cli" compile -j 8 --library "$PWD/vendor/M5StackChan" -b "$board" \
  --build-property "compiler.c.extra_flags=$flags" \
  --build-property "compiler.cpp.extra_flags=$flags" \
  --build-path "$PWD/build" Panel "$@"
# Arduino's flat image assumes 0x10000. Use the actual factory offset below.
rm -f build/Panel.ino.merged.bin
cmp Panel/partitions.csv build/partitions.csv
"${ESPTOOL:-esptool}" --chip esp32p4 merge-bin --pad-to-size 16MB \
  -o build/StackChan-CoreP4X-demo-full.bin 0x2000 build/Panel.ino.bootloader.bin \
  0x8000 build/Panel.ino.partitions.bin 0x900000 build/Panel.ino.bin
