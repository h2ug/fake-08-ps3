#!/bin/bash
# Moves newlib's lock setup (lib_a-lock_internal.o) from constructor priority 106
# (.ctors.65430) to 66 (.ctors.65469) in the installed PPU libc.a, so it runs after
# PSL1GHT's heap/syscall setup (63/64, see psl1ght-constructor-order.patch) and before
# GCC 13's libstdc++ iostream init (90). libg.a is a hardlink of libc.a on a stock install.
# Usage: fix-newlib-lock-priority.sh [path/to/libc.a]   (default: $PS3DEV/ppu/powerpc64-ps3-elf/lib/libc.a)
set -e
LIBC="${1:-$PS3DEV/ppu/powerpc64-ps3-elf/lib/libc.a}"
OBJCOPY="${OBJCOPY:-$PS3DEV/ppu/bin/powerpc64-ps3-elf-objcopy}"
AR="${AR:-$PS3DEV/ppu/bin/powerpc64-ps3-elf-ar}"
OBJDUMP="${OBJDUMP:-$PS3DEV/ppu/bin/powerpc64-ps3-elf-objdump}"
OBJ=lib_a-lock_internal.o

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
cd "$TMP"
"$AR" x "$LIBC" "$OBJ"
if "$OBJDUMP" -h "$OBJ" | grep -q '\.ctors\.65469'; then
    echo "already patched: $LIBC"; exit 0
fi
"$OBJDUMP" -h "$OBJ" | grep -q '\.ctors\.65430' || { echo "no .ctors.65430 in $OBJ: newlib changed, recheck" >&2; exit 1; }
[ -e "$LIBC.orig-prio" ] || cp -p "$LIBC" "$LIBC.orig-prio"
"$OBJCOPY" --rename-section .ctors.65430=.ctors.65469 "$OBJ"
"$AR" r "$LIBC" "$OBJ"    # in place, so a hardlinked libg.a gets it too
echo "patched: $LIBC"
