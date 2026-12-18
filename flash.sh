#!/bin/bash
set -eu
cd "$(dirname "$0")"
: "${PORT:?Set PORT to the CoreP4X serial port}"
tool="${ESPTOOL:-esptool}"
cmp Panel/partitions.csv build/partitions.csv
"$tool" --chip esp32p4 -p "$PORT" -b 921600 write-flash 0x2000 build/Panel.ino.bootloader.bin 0x8000 build/Panel.ino.partitions.bin 0x900000 build/Panel.ino.bin
