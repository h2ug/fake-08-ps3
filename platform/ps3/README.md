# FAKE-08 for PS3

A PlayStation 3 port of [FAKE-08](https://github.com/jtothebell/fake-08), the homebrew PICO-8 emulator, built with PSL1GHT. It runs PICO-8 carts (`.p8` and `.p8.png`) on a PS3 with custom firmware or HEN, and in the RPCS3 emulator.

Tested on a real PS3 (HFW 4.91 + HEN) with Celeste, Five Nights at Freddy's (PICO-8) and others, and in RPCS3 0.0.43.

> **Images notice:** the XMB icon (`ICON0.PNG`, from `icon-source.png`) and XMB background (`pkgfiles/PIC1.PNG`, from `pic1-source.png`) are PICO-8 artwork that **I did not make and do not own**. They are included only to make the app look nice in the XMB. If you are the owner and want them removed, open an issue or contact me and I will take them down right away, no questions asked.
>
> FAKE-08 is not affiliated with or supported by Lexaloffle Games, the makers of PICO-8. Please buy PICO-8 to support them: https://www.lexaloffle.com/pico-8.php

## Install

1. Install `FAKE08.pkg` on the PS3 (for example, copy it to the console over FTP with webMAN MOD and install it from Package Manager).
2. Put your carts in `/dev_hdd0/pico8/carts/` (the folder is created on first launch). Subfolders work too.
3. Launch **FAKE-08** from the Game column.

Settings, save data (`cdata/`) and the log (`pico.log`) live in `/dev_hdd0/pico8/`.

## Controls

| PS3 | Does |
| --- | --- |
| D-pad / left stick | PICO-8 directions |
| Cross or Triangle | ❎ (X) |
| Circle or Square | 🅾️ (O) |
| START | Pause menu |
| SELECT | Cycle screen size (pixel perfect, stretch, ...) |
| SELECT + START | Quit to the XMB |
| R3 (click right stick) | CRT filter on/off (scanlines, rounded corners, softer colors) |
| L1 (cart menu) | Switch between the classic text menu and the visual cart browser |
| Right stick / R2 / L2 | Mouse cursor / left click / right click, for carts that use the PICO-8 devkit mouse |

### Visual cart browser

Press **L1** in the cart menu to switch to a carousel of cartridges that shows each cart's label art, title and author. Left/right moves one cart, up/down jumps five, Cross plays (or opens a folder), Circle goes back up a folder. Your choice of menu and the last cart you played are remembered.

## Building

You need the [ps3toolchain](https://github.com/ps3dev/ps3toolchain) (GCC 13, PSL1GHT, ps3libraries with SDL2) **plus the fixes in [`toolchain-patches/`](toolchain-patches/)**. Without them the app hangs before `main()` or freezes after a few hundred frames.

```sh
source ~/ps3dev-env.sh      # sets PS3DEV, PSL1GHT, PATH
make -C platform/ps3        # -> platform/ps3/FAKE08.self (boot this in RPCS3)
make -C platform/ps3 pkg    # -> platform/ps3/FAKE08.pkg  (install this on the PS3)
```

In RPCS3, boot `FAKE08.self` (not the `.elf`). Carts go in RPCS3's `dev_hdd0/pico8/carts/`.

### Toolchain patches

| File | Applies to | Why |
| --- | --- | --- |
| `psl1ght-constructor-order.patch` | PSL1GHT source (`patch -p1`), then rebuild and reinstall PSL1GHT | GCC 13's libstdc++ sets up `std::cout` at constructor priority 90, before PSL1GHT's heap and syscalls (103-105) exist, so startup hung. Moves `sbrk_init` to 63, `__syscalls_init` to 64, `__glob_file_init` to 67. |
| `fix-newlib-lock-priority.sh` | Installed `libc.a` (run once after installing the toolchain) | Same problem for newlib's lock setup: moves it to priority 66. Keeps a backup as `libc.a.orig-prio`. |
| `sdl2-psl1ght-rsx-freeze-fixes.patch` | `sdl2_psl1ght` source in ps3libraries (`patch -p1`), then rebuild and reinstall SDL2 | 1) A bigger RSX command buffer (64 KB → 512 KB): the small one froze the GPU at its first wrap-around. 2) Makes room in the command buffer before `gcmSetFlip`, so the buffer never wraps in the middle of a flip (froze RPCS3 at frame 4404, with the music still playing). |

The PS3 `Makefile` also moves libstdc++'s iostream constructor after the PSL1GHT runtime with `objcopy` (see the comment in it), so that part needs no toolchain change.

## Credits

- [FAKE-08](https://github.com/jtothebell/fake-08) by jtothebell and contributors (MIT), on which everything here is built.
- [PSL1GHT](https://github.com/ps3dev/PSL1GHT), [ps3toolchain](https://github.com/ps3dev/ps3toolchain) and the SDL2 PSL1GHT port.
- PICO-8 by Lexaloffle Games.
