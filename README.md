<p align="center">
  <img src="platform/ps3/media/banner.png" alt="FAKE-08 on PS3: PICO-8 artwork of a little computer surrounded by game characters" width="480">
</p>

# FAKE-08 for PS3

Play PICO-8 games on a PlayStation 3.

This is a PS3 port of [FAKE-08](https://github.com/jtothebell/fake-08), a free, open-source PICO-8 player by jtothebell. FAKE-08 does the actual emulation; this fork adds the PS3 version on top of it. It runs on a PS3 with HEN or custom firmware, and in the RPCS3 emulator.

## Download

Get **`FAKE-08-PS3.pkg`** from the [latest release](https://github.com/h2ug/fake-08-ps3/releases/latest). If your package installer won't take it, try `FAKE-08-PS3-debug.pkg` (same app, different package format).

## Setup

1. Install the `.pkg` on your PS3 (for example, copy it over with webMAN MOD's FTP and install it from Package Manager).
2. Put your carts (`.p8` or `.p8.png` files) in `/dev_hdd0/pico8/carts/`. The folder is created the first time you open the app. Subfolders work too.
3. Open **FAKE-08** from the Game column.

You need your own carts. Many free ones are on the [PICO-8 forum](https://www.lexaloffle.com/bbs/?cat=7).

## Controls

| Button | Does |
| --- | --- |
| D-pad / left stick | Move |
| Cross or Triangle | ❎ |
| Circle or Square | 🅾️ |
| START | Pause menu |
| SELECT | Change screen size |
| SELECT + START | Back to the XMB |
| R3 | CRT filter on/off (also in the settings) |
| L1 (in the cart menu) | Switch between the picture menu and the text menu |
| Right stick, R2, L2 | Mouse, left click, right click (for carts that use a mouse) |

Two or more players: each controller you connect is the next player (the first one is player 1). START, SELECT, R3, L1 and the mouse work from any controller.

## Good to know

- Not every PICO-8 game works perfectly: FAKE-08 is a re-creation of PICO-8, not the real thing.
- Settings, saves and the log are in `/dev_hdd0/pico8/`.
- The mouse cursor speed can be changed in the pause menu: "exit to settings" > input > cursor speed.
- If your TV cuts off the edges of the picture (common on CRTs), make it smaller in "exit to settings" > video > screen size: width and height go from 70% to 100%.
- To see how fast a game runs, turn on "exit to settings" > video > show fps. It shows frames per second and how busy the PS3 is; under 100% means it keeps up. Most PICO-8 games run at 30 frames a second (that's their normal speed, as in PICO-8), the rest at 60.
- If a game crashes, FAKE-08 goes back to the cart menu and shows the error. It's also written to the log.
- Tested on a real PS3 (HEN 4.91) and in RPCS3, with Celeste, Celeste Classic 2, picohot, a FNAF fan game and more.

## Credits and notices

- **[FAKE-08](https://github.com/jtothebell/fake-08)** by jtothebell and contributors is what this is built on. Almost all of the code is theirs; it's MIT-licensed (see [LICENSE.MD](LICENSE.MD)).
- **PICO-8** is made by [Lexaloffle Games](https://www.lexaloffle.com/pico-8.php). This project isn't affiliated with or endorsed by them. If you like PICO-8, buy it: it's worth it.
- **The XMB icon, the XMB background and the banner above use PICO-8 artwork that I didn't make and don't own.** They're only here so the app looks nice. If you own them and want them removed, [open an issue](https://github.com/h2ug/fake-08-ps3/issues) and I'll take them down right away.
- Made with help from Claude (Anthropic's AI).

## Building it yourself

See [platform/ps3/README.md](platform/ps3/README.md). It needs the PS3 homebrew toolchain plus a few fixes included in this repository.
