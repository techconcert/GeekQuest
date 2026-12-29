#!/usr/bin/env bash
# Compiles the game core for the clock's processor (Xtensa LX106) and counts the instructions per picture in QEMU, and prints the flash size
# of the core. Needs: apt install gcc-xtensa-lx106 qemu-system-misc. No cache or SPI timing: compare numbers, do not read them as milliseconds.
# "cc" is in units of 3.125 instructions.
set -euo pipefail
cd "$(dirname "$0")/../.."
O=${OBJ:-/tmp/clockbench}; mkdir -p "$O"; rm -f "$O"/*.o
X=xtensa-lx106-elf
FL="-Os -mlongcalls -mtext-section-literals -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-threadsafe-statics -ffreestanding -DGQ_TEST_SCENE=0 ${DEFS:-} -Ilib/gamecore/src"
for f in lib/gamecore/src/*.cpp tools/clockbench/bench.cpp tools/clockbench/start.S; do echo "$f"; done | xargs -P4 -I{} sh -c "$X-gcc -c $FL {} -o $O/\$(basename {}).o"
$X-gcc -c -O2 -mlongcalls -mtext-section-literals -ffreestanding tools/clockbench/div.c -o "$O/div.o"
$X-gcc -nostdlib -T tools/clockbench/link.ld -Wl,--gc-sections -Wl,--no-warn-rwx-segments -o "$O/b.elf" "$O"/*.o -lgcc
$X-size "$O/b.elf"
timeout 100 qemu-system-xtensa -M sim -cpu lx106 -m 64 -nographic -monitor none -semihosting -icount shift=3 -kernel "$O/b.elf"
