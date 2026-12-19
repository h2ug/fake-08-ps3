// PS3 (PSL1GHT) host for FAKE-08.
//
// Video and audio go through the shared SDL2 host (platform/SDL2Common), which uses the
// PSL1GHT SDL2 port's RSX video and libaudio drivers. The pads are read here directly with
// ioPad: ioPadGetData only reports changes, so if SDL's joystick driver read the same pads
// it would steal button events. SDL is therefore started without its joystick subsystem
// on PS3 (see oneTimeSetup in sdl2basehost.cpp).

#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <sys/process.h>
#include <io/pad.h>

#include <string>
#include <vector>
using namespace std;

#include "../../SDL2Common/source/sdl2basehost.h"
#include "../../../source/host.h"
#include "../../../source/hostVmShared.h"
#include "../../../source/logger.h"
#include "../../../source/filehelpers.h"

#include <SDL2/SDL.h>

// priority 1001, 1 MB stack for the main thread (Lua and the VM need more than the default)
SYS_PROCESS_PARAM(1001, 0x100000);

#define WINDOW_FLAGS    SDL_WINDOW_FULLSCREEN
#define RENDERER_FLAGS  SDL_RENDERER_ACCELERATED
#define PIXEL_FORMAT    SDL_PIXELFORMAT_ARGB8888

// Carts, settings, save data and the log all live in one folder that is easy to reach over FTP.
#define PS3_BASE_DIR    "/dev_hdd0/pico8"

static string _ps3SettingsPrefix = PS3_BASE_DIR "/";
static string _ps3CartDir        = PS3_BASE_DIR "/carts";
// Overrides for the help text of the built-in cart browser (DefaultCart.h)
static string _ps3CustomBiosLua  =
    "cartpath = \"" PS3_BASE_DIR "/carts/\"\n"
    "selectbtn = \"cross\"\n"
    "pausebtn = \"start\"\n"
    "exitbtn = \"select+start\"\n"
    "switchbtn = \"l1\"\n"
    "sizebtn = \"select to cycle screen sizes\"";

#define PAD_PORTS        7    // controller ports (MAX_PADS in io/pad.h is 127, which is not a port count)
#define PAD_ANALOG_LEN   8    // padData.len needed for the stick values to be present
#define ANALOG_DEADZONE  48   // stick axes run 0..255 and rest at about 128

static padData _pad[PAD_PORTS];
static bool _padsReady = false;
static bool _selectWasHeld = false;
static bool _selectComboUsed = false;
static bool _crtBtnWasHeld = false;

// Mouse for devkit carts (poke(0x5f2d,1), stat(32..34)): the right stick moves a cursor
// over the 128x128 PICO-8 screen, R2 = left button, L2 = right button. The VM only hands
// these to a cart that has turned devkit mode on, so other carts are unaffected.
#define CURSOR_DEADZONE  24   // right stick: smaller than the d-pad one, for fine aiming
#define CURSOR_MAX_SPEED 5.0f // pico pixels per input read at full tilt, at "normal" speed
                              // (one read per _update: ~150 px/s in 30 fps carts, 300 in 60 fps)
static float _cursorX = 64.0f, _cursorY = 64.0f;

// Cursor speed chosen in the settings cart (input > cursor speed), saved as "cursorspeed"
// in settings.ini: 0 very slow, 1 slow, 2 normal, 3 fast, 4 very fast.
int cursorSpeed = CURSOR_SPEED_NORMAL;
static const float _cursorSpeedFactor[CURSOR_SPEED_LEVELS] = { 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };

static float stickToSpeed(int v) {
    float d = (float)v - 128.0f;
    float mag = d < 0 ? -d : d;
    if (mag <= CURSOR_DEADZONE) return 0.0f;
    float t = (mag - CURSOR_DEADZONE) / (127.0f - CURSOR_DEADZONE);
    if (t > 1.0f) t = 1.0f;
    int level = (cursorSpeed >= 0 && cursorSpeed < CURSOR_SPEED_LEVELS) ? cursorSpeed : CURSOR_SPEED_NORMAL;
    float speed = CURSOR_MAX_SPEED * _cursorSpeedFactor[level] * t * t;  // squared: slow near the centre for precision
    return d < 0 ? -speed : speed;
}

// CRT filter switch, read by drawFrame in sdl2basehost.cpp
extern bool crtTogglePressed;
// L1 in the cart browser switches between the classic and visual menus (vm.cpp)
extern bool menuSwitchPressed;
static bool _menuBtnWasHeld = false;

static void resetPad(padData& p) {
    memset(&p, 0, sizeof(p));
    p.ANA_L_H = p.ANA_L_V = p.ANA_R_H = p.ANA_R_V = 128;
}

static void ensureDir(const string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        mkdir(path.c_str(), 0777);
    }
}

// Button layout. Cross and Circle match the symbols PICO-8 games print on screen
// (as in FAKE-08's Vita port): Cross = ❎ (X), Circle = 🅾️ (O). Square = 🅾️ and Triangle = ❎
// as well, so Square + Cross also works, laid out like the Z/X keys on a keyboard.
// D-pad or left stick = directions, START = pause menu, R3 (click the right stick) = CRT filter on/off,
// L1 in the cart browser = classic / visual menu.
// Devkit (mouse) carts: right stick = cursor, R2 = left click, L2 = right click.
static uint8_t padToP8(const padData& p) {
    uint8_t r = 0;
    if (p.BTN_LEFT  || p.ANA_L_H < 128 - ANALOG_DEADZONE) r |= P8_KEY_LEFT;
    if (p.BTN_RIGHT || p.ANA_L_H > 128 + ANALOG_DEADZONE) r |= P8_KEY_RIGHT;
    if (p.BTN_UP    || p.ANA_L_V < 128 - ANALOG_DEADZONE) r |= P8_KEY_UP;
    if (p.BTN_DOWN  || p.ANA_L_V > 128 + ANALOG_DEADZONE) r |= P8_KEY_DOWN;
    if (p.BTN_CIRCLE || p.BTN_SQUARE)   r |= P8_KEY_O;
    if (p.BTN_CROSS  || p.BTN_TRIANGLE) r |= P8_KEY_X;
    if (p.BTN_START) r |= P8_KEY_PAUSE;
    return r;
}


Host::Host(int windowWidth, int windowHeight)
{
    ensureDir(PS3_BASE_DIR);
    ensureDir(_ps3CartDir);
    ensureDir(_ps3SettingsPrefix + "cdata");

    _padsReady = ioPadInit(PAD_PORTS) == 0;
    for (int i = 0; i < PAD_PORTS; i++) {
        resetPad(_pad[i]);
    }

    // Full screen at the current TV mode (720p, 1080p, ...)
    SDL_Init(SDL_INIT_VIDEO);
    SDL_DisplayMode current;
    int w = 1280, h = 720;
    if (SDL_GetCurrentDisplayMode(0, &current) == 0 && current.w > 0 && current.h > 0) {
        w = current.w;
        h = current.h;
    }
    Logger_Write("TV mode %dx%d\n", w, h);

    setPlatformParams(
        windowWidth  ? windowWidth  : w,
        windowHeight ? windowHeight : h,
        WINDOW_FLAGS,
        RENDERER_FLAGS,
        PIXEL_FORMAT,
        _ps3SettingsPrefix,
        _ps3CustomBiosLua,
        _ps3CartDir
    );
}

InputState_t Host::scanInput(){
    // Also pumps the PSL1GHT sysutil callbacks: "Quit Game" in the XMB arrives as SDL_QUIT.
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            quit = 1;
        }
    }

    // Connected controllers are players 1, 2, ... in port order, so one pad is always player 1.
    // START (pause), SELECT, R3, L1 and the mouse work from any of them.
    uint8_t held = 0;
    uint8_t otherHeld[7] = {0};
    int player = 0;
    bool selectHeld = false;
    bool startHeld = false;
    bool crtBtnHeld = false;
    bool menuBtnHeld = false;
    float cursorDX = 0.0f, cursorDY = 0.0f;
    uint8_t mouseBtns = 0;

    padInfo info;
    if (_padsReady && ioPadGetInfo(&info) == 0) {
        for (int i = 0; i < PAD_PORTS; i++) {
            if (!info.status[i]) {
                resetPad(_pad[i]);
                continue;
            }
            padData d;
            // len == 0 means nothing changed since the last read: keep the previous state
            if (ioPadGetData(i, &d) == 0 && d.len > 0) {
                _pad[i] = d;
                if (d.len < PAD_ANALOG_LEN) {
                    // digital-only report: no stick values, so don't read zeros as up-left
                    _pad[i].ANA_L_H = _pad[i].ANA_L_V = 128;
                    _pad[i].ANA_R_H = _pad[i].ANA_R_V = 128;
                }
            }
            uint8_t buttons = padToP8(_pad[i]);
            if (player == 0) {
                held |= buttons;
            } else {
                held |= buttons & P8_KEY_PAUSE;  // the pause menu belongs to player 1
                if (player <= 7) otherHeld[player - 1] = buttons & ~P8_KEY_PAUSE;
            }
            player++;
            selectHeld |= _pad[i].BTN_SELECT != 0;
            startHeld  |= _pad[i].BTN_START != 0;
            crtBtnHeld |= _pad[i].BTN_R3 != 0;
            menuBtnHeld |= _pad[i].BTN_L1 != 0;
            cursorDX += stickToSpeed(_pad[i].ANA_R_H);
            cursorDY += stickToSpeed(_pad[i].ANA_R_V);
            if (_pad[i].BTN_R2) mouseBtns |= 1;
            if (_pad[i].BTN_L2) mouseBtns |= 2;
        }
    }

    // R3 turns the CRT filter on/off (it used to be L1 / R1, which got pressed by accident)
    if (crtBtnHeld && !_crtBtnWasHeld) {
        crtTogglePressed = true;
    }
    _crtBtnWasHeld = crtBtnHeld;

    // L1: one press = one menu switch. Only the cart browser reads (and clears) it, so drop
    // a press it didn't take: otherwise an L1 press in a game would switch the menu later.
    menuSwitchPressed = menuBtnHeld && !_menuBtnWasHeld;
    _menuBtnWasHeld = menuBtnHeld;

    // SELECT + START quits to the XMB. SELECT on its own cycles the screen size when it is
    // released, so pressing SELECT to start the quit combo doesn't also change the size.
    if (selectHeld && startHeld) {
        quit = 1;
        _selectComboUsed = true;
    }
    stretchKeyPressed = _selectWasHeld && !selectHeld && !_selectComboUsed;
    if (!selectHeld) {
        _selectComboUsed = false;
    }
    _selectWasHeld = selectHeld;

    if (selectHeld) {
        held &= ~P8_KEY_PAUSE;  // START pressed with SELECT is the quit combo, not pause
    }

    _cursorX += cursorDX;
    _cursorY += cursorDY;
    if (_cursorX < 0.0f) _cursorX = 0.0f;
    if (_cursorX > 127.0f) _cursorX = 127.0f;
    if (_cursorY < 0.0f) _cursorY = 0.0f;
    if (_cursorY > 127.0f) _cursorY = 127.0f;

    currKDown = held & ~currKHeld;
    currKHeld = held;

    InputState_t state {
        currKDown,
        currKHeld,
        (int16_t)_cursorX,
        (int16_t)_cursorY,
        mouseBtns,
        false,
        ""
    };
    for (int p = 0; p < 7; p++) {
        state.otherPlayersHeld[p] = otherHeld[p];
    }
    return state;
}

vector<string> Host::listcarts(){
    vector<string> carts;

    DIR *dir = opendir(_cartDirectory.c_str());
    if (dir != NULL) {
        struct dirent *ent;
        while ((ent = readdir(dir)) != NULL) {
            if (isCartFile(ent->d_name)) {
                carts.push_back(ent->d_name);
            }
        }
        closedir(dir);
    }
    Logger_Write("Host::listcarts %s: %d carts\n", _cartDirectory.c_str(), (int)carts.size());

    return carts;
}

std::vector<std::string> Host::listdirs() {
    std::vector<std::string> dirs;

    DIR *dir = opendir(_cartDirectory.c_str());
    if (dir != NULL) {
        struct dirent *ent;
        while ((ent = readdir(dir)) != NULL) {
            if (ent->d_name[0] == '.') {
                continue;
            }
            std::string fullPath = _cartDirectory + "/" + ent->d_name;
            DIR* testDir = opendir(fullPath.c_str());
            if (testDir != NULL) {
                closedir(testDir);
                dirs.push_back(ent->d_name);
            }
        }
        closedir(dir);
    }

    return dirs;
}
