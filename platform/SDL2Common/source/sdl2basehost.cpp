
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <math.h>

#include <fstream>
#include <iostream>
using namespace std;

#include "sdl2basehost.h"
#include "../../../source/hostVmShared.h"
#include "../../../source/nibblehelpers.h"
#include "../../../source/logger.h"
#include "../../../source/filehelpers.h"

// sdl
#include <SDL2/SDL.h>
#ifdef __PS3__
#include <unistd.h>
#endif

#define SAMPLERATE 22050
#define SAMPLESPERBUF (SAMPLERATE / 30)
#define NUM_BUFFERS 2

int _windowWidth = 128;
int _windowHeight = 128;


int _screenWidth = 128;
int _screenHeight = 128;

int _maxNoStretchWidth = 128;
int _maxNoStretchHeight = 128;

const int PicoScreenWidth = 128;
const int PicoScreenHeight = 128;

uint32_t _windowFlags;
uint32_t _rendererFlags;
uint32_t _pixelFormat;

uint32_t last_time;
uint32_t now_time;
uint32_t frame_time;
uint32_t targetFrameTimeMs;

uint8_t currKDown;
uint8_t currKHeld;
bool stretchKeyPressed = false;

Audio* _audio;

SDL_Window* window;
SDL_Renderer *renderer;
SDL_Texture *texture = NULL;
SDL_AudioSpec want, have;
SDL_AudioDeviceID dev;
void *pixels;
uint8_t *base;
int pitch;

SDL_Rect DestR;
SDL_Rect SrcR;
double textureAngle;
SDL_RendererFlip flip;

int joystickCount = 0;

bool audioInitialized = false;

#ifdef __PS3__
#include "SimpleIni.h"
extern CSimpleIniA settingsIni;   // hostCommonFunctions.cpp

// ---------------------------------------------------------------------------------------------
#ifdef __PS3__
// FPS counter (settings > video > show fps, saved as "showfps"): frames per second, and
// how busy each frame was: the time from the end of the wait for the frame until the
// picture is ready (running the cart, then building the picture, CRT filter included),
// as a share of the time that passed. Presenting isn't counted: it waits for vsync.
// Seconds 2 fps below the target (60, or 30 for 30 fps carts) or above 90% busy are written
// to the log, shown or not.
// ---------------------------------------------------------------------------------------------
bool showFps = false;
static int pacingFps = 60;          // frames a second asked for: 60, or 30 for 30 fps carts
static int pacingRemainder = 0;     // ms left over from 1000 / fps, added a ms at a time
static Uint64 statFreq = 0;
static Uint64 statFrameStart = 0;   // when the wait for this frame ended
static Uint64 statSecondStart = 0;
static Uint64 statBusy = 0;         // busy time this second
static Uint64 statSleep = 0;        // time in SDL_Delay this second
static Uint64 statPresent = 0;      // time in SDL_RenderPresent (waits for vsync)
static Uint64 statLastBegin = 0;
static Uint64 statMaxFrame = 0;     // longest frame this second
static Uint64 statDrawStart = 0;    // when drawFrame started: before it is the cart's part
static Uint64 statDraw = 0;         // building the picture this second (part of busy)

// Screen clears still to do: the PSL1GHT renderer clears the whole screen with the CPU,
// straight into video memory, so only after the picture moves or changes size (once for
// each of its two screen buffers, and one more), not every frame.
static int screenClearsLeft = 3;

// how long usleep(200) really takes here (SDL's wait for the screen refresh uses it), logged once
static void statMeasureSleep() {
    Uint64 freq = SDL_GetPerformanceFrequency(), lo = ~0ull, hi = 0, sum = 0;
    for (int i = 0; i < 30; i++) {
        Uint64 t = SDL_GetPerformanceCounter();
        usleep(200);
        Uint64 d = SDL_GetPerformanceCounter() - t;
        sum += d;
        if (d < lo) lo = d;
        if (d > hi) hi = d;
    }
    Logger_Write("usleep(200) takes %d-%d us, %d on average\n", (int)(lo * 1000000 / freq),
        (int)(hi * 1000000 / freq), (int)(sum / 30 * 1000000 / freq));
}
static int statFrames = 0;
static bool statBusyDone = false;   // this frame's busy time is counted
static char statText[16] = "";

static void statFrameBegin() {
    Uint64 now = SDL_GetPerformanceCounter();
    if (statFreq == 0) {
        statMeasureSleep();
        statFreq = SDL_GetPerformanceFrequency();
        now = SDL_GetPerformanceCounter();
        statSecondStart = now;
    }
    statFrames++;
    if (statLastBegin != 0 && now - statLastBegin > statMaxFrame) {
        statMaxFrame = now - statLastBegin;
    }
    statLastBegin = now;
    Uint64 elapsed = now - statSecondStart;
    if (elapsed >= statFreq) {
        int fps = (int)((statFrames * statFreq + elapsed / 2) / elapsed);
        int busy = (int)(statBusy * 100 / elapsed);
        snprintf(statText, sizeof statText, "%d %d%%", fps, busy);
        if (fps < pacingFps - 2 || busy > 90) {
            // where the rest of the time went: sleeping to pace frames, presenting
            Logger_Write("slow second: %d fps, %d%% busy (%d%% drawing), %d%% sleep, %d%% present, longest frame %d ms\n",
                fps, busy, (int)(statDraw * 100 / elapsed), (int)(statSleep * 100 / elapsed),
                (int)(statPresent * 100 / elapsed), (int)(statMaxFrame * 1000 / statFreq));
        }
        statFrames = 0;
        statBusy = 0;
        statSleep = 0;
        statPresent = 0;
        statDraw = 0;
        statMaxFrame = 0;
        statSecondStart = now;
    }
    statFrameStart = now;
    statBusyDone = false;
}

// SDL waits for the previous frame's flip (at the screen refresh) by checking and then
// sleeping 200 us, again and again (statMeasureSleep logs how long that sleep really is).
// Checking without sleeping instead (yielding) made RPCS3 run at 20 fps: the flip there only
// completes while the thread sleeps. So SDL's wait is left as it is.
static void statPresentFrame() {
    Uint64 t = SDL_GetPerformanceCounter();
    SDL_RenderPresent(renderer);
    statPresent += SDL_GetPerformanceCounter() - t;
}

// call when the picture is ready, before presenting it
static void statFrameReady() {
    if (!statBusyDone && statFreq != 0) {
        Uint64 now = SDL_GetPerformanceCounter();
        statBusy += now - statFrameStart;
        if (statDrawStart > statFrameStart) statDraw += now - statDrawStart;
        statBusyDone = true;
    }
}

// 3x5 digits, space and %, a row of 3 bits per line from the top
static uint16_t statGlyph(char c) {
    static const uint16_t digits[10] = {
        075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717 };
    if (c >= '0' && c <= '9') return digits[c - '0'];
    if (c == '%') return 051245;
    return 0;
}

// draws statText, white on black, with its top right corner at (right, top), in pixels of
// size scale, into a 32-bit buffer of width w and height h
static void statDrawText(Uint32* px, int pitchPx, int w, int h, int right, int top, int scale) {
    int len = (int)strlen(statText);
    if (len == 0) return;
    int boxW = (len * 4 + 1) * scale, boxH = 7 * scale;
    int left = right - boxW;
    for (int y = 0; y < boxH; y++) {
        int py = top + y;
        if (py < 0 || py >= h) continue;
        int gy = y / scale - 1;               // glyph row, -1 and 5 are the box border
        for (int x = 0; x < boxW; x++) {
            int pxx = left + x;
            if (pxx < 0 || pxx >= w) continue;
            int cx = x / scale - 1;           // column inside the text, 4 per char
            bool on = false;
            if (gy >= 0 && gy < 5 && cx >= 0 && cx % 4 < 3) {
                uint16_t g = statGlyph(statText[cx / 4]);
                on = (g >> ((4 - gy) * 3 + (2 - cx % 4))) & 1;
            }
            px[py * pitchPx + pxx] = on ? 0xFFFFFFFFu : 0xFF000000u;
        }
    }
}
#endif

// CRT filter (PS3). The PSL1GHT renderer can't blend (its RenderCopy is a plain RSX scaled
// copy), so the effect is drawn on the CPU straight into a screen-sized texture: scanlines,
// a soft RGB aperture mask, a vignette and rounded corners. Every shade factor is baked into a
// per-frame lookup table, so each output pixel is a single table read.
// Toggled with R3 (see PS3Host.cpp); the choice is saved as "crt" in settings.ini.
// ---------------------------------------------------------------------------------------------
bool crtEnabled = false;
bool crtTogglePressed = false;

// Picture size in percent of what the stretch mode gives (settings > video > screen size),
// for CRT TVs whose overscan hides the edges. Saved as "screenw" / "screenh" in settings.ini.
int screenSizeW = SCREEN_SIZE_MAX;
int screenSizeH = SCREEN_SIZE_MAX;

static int clampScreenSize(long v) {
    return v < SCREEN_SIZE_MIN ? SCREEN_SIZE_MIN : (v > SCREEN_SIZE_MAX ? SCREEN_SIZE_MAX : (int)v);
}

#define CRT_SCAN_LEVELS  4   // brightness steps across one pico pixel row
#define CRT_VBANDS       8   // vertical vignette steps
#define CRT_PHASES       3   // aperture mask: R, G, B stripes
#define CRT_HBANDS       8   // horizontal vignette steps
#define CRT_ROWCLASSES   (CRT_SCAN_LEVELS * CRT_VBANDS)
#define CRT_COLCOMBOS    (CRT_PHASES * CRT_HBANDS)

static SDL_Texture* crtTexture = NULL;
static int crtTexW = 0, crtTexH = 0;          // allocated size (whole window, width padded)
static int crtW = 0, crtH = 0;                // size the tables were built for
static int crtSrcW = 0, crtSrcH = 0;          // pico area (64 or 128) they were built for
static uint8_t*  crtPxMap = NULL;             // output x -> pico x
static uint16_t* crtColOff = NULL;            // output x -> column combo * 16
static uint8_t*  crtPyMap = NULL;             // output y -> pico y
static uint8_t*  crtRowClass = NULL;          // output y -> row class
static uint16_t* crtCut = NULL;               // output y -> black pixels at each end (corners)
// shade per channel, 0..256, for [row class][column combo]
static uint16_t crtShade[CRT_ROWCLASSES][CRT_COLCOMBOS][3];
static uint32_t crtLut[CRT_ROWCLASSES][CRT_COLCOMBOS][16];
static uint8_t  crtNib[128 * 128];

static void crtFreeTables() {
    free(crtPxMap); free(crtColOff); free(crtPyMap); free(crtRowClass); free(crtCut);
    crtPxMap = crtPyMap = crtRowClass = NULL;
    crtColOff = crtCut = NULL;
    crtW = crtH = 0;
}

// vignette falloff for t in -1..1: 1 in the middle, about 0.8 at the very edge
static float crtVignette(float t) {
    float t2 = t * t;
    return 1.0f - 0.2f * t2 * t2;
}

static void crtBuildTables(int w, int h, int srcW, int srcH) {
    crtFreeTables();
    crtPxMap    = (uint8_t*)  malloc(w);
    crtColOff   = (uint16_t*) malloc(w * sizeof(uint16_t));
    crtPyMap    = (uint8_t*)  malloc(h);
    crtRowClass = (uint8_t*)  malloc(h);
    crtCut      = (uint16_t*) malloc(h * sizeof(uint16_t));
    crtW = w; crtH = h; crtSrcW = srcW; crtSrcH = srcH;

    float vmin = crtVignette(1.0f);
    for (int x = 0; x < w; x++) {
        crtPxMap[x] = (uint8_t)(x * srcW / w);
        float v = crtVignette((x + 0.5f) * 2.0f / w - 1.0f);
        int band = (int)((1.0f - v) / (1.0f - vmin) * (CRT_HBANDS - 1) + 0.5f);
        // the stripes are 1 output pixel wide when a pico pixel spans 3+ of them, else off
        int phase = (w >= srcW * 3) ? (x % CRT_PHASES) : 0;
        crtColOff[x] = (uint16_t)((band * CRT_PHASES + phase) * 16);
    }

    // rounded corners, radius ~1/20 of the shorter side
    int radius = (w < h ? w : h) / 20;
    for (int y = 0; y < h; y++) {
        crtPyMap[y] = (uint8_t)(y * srcH / h);
        // position inside the pico row, 0..1 (scanline gap at the bottom of each row)
        float frac = ((y * srcH) % h + 0.5f * srcH) / (float)h;
        int level = (int)(frac * CRT_SCAN_LEVELS);
        if (level >= CRT_SCAN_LEVELS) level = CRT_SCAN_LEVELS - 1;
        if (h < srcH * 2) level = 0;   // no room for scanlines
        float v = crtVignette((y + 0.5f) * 2.0f / h - 1.0f);
        int band = (int)((1.0f - v) / (1.0f - vmin) * (CRT_VBANDS - 1) + 0.5f);
        crtRowClass[y] = (uint8_t)(band * CRT_SCAN_LEVELS + level);

        int cut = 0;
        int dy = y < radius ? radius - y : (y >= h - radius ? y - (h - radius - 1) : 0);
        if (dy > 0) {
            float dx = sqrtf((float)(radius * radius - dy * dy));
            cut = radius - (int)dx;
        }
        crtCut[y] = (uint16_t)cut;
    }

    // scanline brightness by position in the pico row: full, full, a bit dimmer, dark gap
    static const float scan[CRT_SCAN_LEVELS] = { 1.08f, 1.08f, 0.92f, 0.55f };
    // aperture mask: each stripe keeps its own channel, dims the other two a little
    static const float mask[CRT_PHASES][3] = {
        { 1.0f, 0.82f, 0.82f }, { 0.82f, 1.0f, 0.82f }, { 0.82f, 0.82f, 1.0f } };
    bool useMask = w >= srcW * 3;
    for (int rc = 0; rc < CRT_ROWCLASSES; rc++) {
        int vband = rc / CRT_SCAN_LEVELS, level = rc % CRT_SCAN_LEVELS;
        float vv = 1.0f - (1.0f - vmin) * vband / (CRT_VBANDS - 1);
        for (int cc = 0; cc < CRT_COLCOMBOS; cc++) {
            int hband = cc / CRT_PHASES, phase = cc % CRT_PHASES;
            float hv = 1.0f - (1.0f - vmin) * hband / (CRT_HBANDS - 1);
            for (int ch = 0; ch < 3; ch++) {
                float s = scan[level] * vv * hv * (useMask ? mask[phase][ch] * 1.1f : 1.0f);
                crtShade[rc][cc][ch] = (uint16_t)(s * 256.0f + 0.5f);
            }
        }
    }
}

static inline uint8_t crtMul(uint8_t c, uint16_t s) {
    uint32_t v = ((uint32_t)c * s) >> 8;
    return v > 255 ? 255 : (uint8_t)v;
}

// Draws the frame through the CRT filter into crtTexture, sized like DestR. Returns false if
// the texture can't be made, in which case the caller draws the plain frame instead.
static bool crtDrawFrame(const Color* palette, uint8_t* screenPaletteMap) {
    if (!crtTexture) {
        crtTexW = (_windowWidth + 15) & ~15;   // keep the pitch a multiple of 64 bytes
        crtTexH = _windowHeight;
        crtTexture = SDL_CreateTexture(renderer, _pixelFormat, SDL_TEXTUREACCESS_STREAMING, crtTexW, crtTexH);
        if (!crtTexture) {
            Logger_Write("CRT texture %dx%d failed: %s\n", crtTexW, crtTexH, SDL_GetError());
            crtEnabled = false;
            return false;
        }
    }
    int w = DestR.w < crtTexW ? DestR.w : crtTexW;
    int h = DestR.h < crtTexH ? DestR.h : crtTexH;
    if (w != crtW || h != crtH || SrcR.w != crtSrcW || SrcR.h != crtSrcH) {
        crtBuildTables(w, h, SrcR.w, SrcR.h);
    }

    for (int c = 0; c < 16; c++) {
        Color col = palette[screenPaletteMap[c] & 0x8f];
        for (int rc = 0; rc < CRT_ROWCLASSES; rc++) {
            for (int cc = 0; cc < CRT_COLCOMBOS; cc++) {
                const uint16_t* s = crtShade[rc][cc];
                crtLut[rc][cc][c] = 0xFF000000u | ((Uint32)crtMul(col.Red, s[0]) << 16)
                                  | ((Uint32)crtMul(col.Green, s[1]) << 8) | crtMul(col.Blue, s[2]);
            }
        }
    }

    void* px; int texPitch;
    if (SDL_LockTexture(crtTexture, NULL, &px, &texPitch) != 0) {
        return false;
    }
    for (int y = 0; y < h; y++) {
        Uint32* out = (Uint32*)((Uint8*)px + y * texPitch);
        const uint8_t* src = crtNib + crtPyMap[y] * 128;
        const uint32_t* lut = &crtLut[crtRowClass[y]][0][0];
        int cut = crtCut[y];
        int x = 0;
        for (; x < cut; x++) out[x] = 0xFF000000u;
        for (; x < w - cut; x++) out[x] = lut[crtColOff[x] + src[crtPxMap[x]]];
        for (; x < w; x++) out[x] = 0xFF000000u;
    }
    statFrameReady();
    if (showFps) {
        int scale = h / 128 > 0 ? h / 128 : 1;
        int top = 4 * scale;
        statDrawText((Uint32*)px, texPitch / 4, w, h, w - crtCut[top] - 4 * scale, top, scale);
    }
    SDL_UnlockTexture(crtTexture);

    SDL_Rect src = { 0, 0, w, h };
    SDL_Rect dst = { DestR.x, DestR.y, w, h };
    SDL_RenderCopy(renderer, crtTexture, &src, &dst);
    return true;
}

static void crtCleanup() {
    if (crtTexture) {
        SDL_DestroyTexture(crtTexture);
        crtTexture = NULL;
    }
    crtFreeTables();
}
#endif


void postFlipFunction(){
    // We're done rendering, so we end the frame here.
    SDL_UnlockTexture(texture);
#ifdef __PS3__
    // The PSL1GHT SDL2 renderer silently ignores SDL_RenderCopyEx (nothing is drawn), so
    // drawFrame applies the flip/rotation modes itself and the frame is drawn with RenderCopy.
    SDL_RenderCopy(renderer, texture, &SrcR, &DestR);
#else
    SDL_RenderCopyEx(renderer, texture, &SrcR, &DestR, textureAngle, NULL, flip);
#endif

#ifdef __PS3__
    statPresentFrame();
#else
    SDL_RenderPresent(renderer);
#endif
}

void audioCleanup(){
    audioInitialized = false;

    SDL_CloseAudioDevice(dev);
}


void FillAudioDeviceBuffer(void* UserData, Uint8* DeviceBuffer, int Length)
{
    _audio->FillAudioBuffer(DeviceBuffer, 0, Length / 4);
}

void audioSetup(){
    //modifed from SDL docs: https://wiki.libsdl.org/SDL_OpenAudioDevice

    SDL_memset(&want, 0, sizeof(want)); /* or SDL_zero(want) */
    want.freq = SAMPLERATE;
    want.format = AUDIO_S16SYS; // native endian: Audio::FillAudioBuffer writes host int16
    want.channels = 2;
    want.samples = 512;  // Lower buffer size for reduced audio latency (~23ms vs ~186ms)
    want.callback = FillAudioDeviceBuffer;
    

    dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (dev == 0) {
        Logger_Write("Failed to open audio: %s", SDL_GetError());
    } else {
        if (have.format != want.format) { /* we let this one thing change. */
            Logger_Write("We didn't get requested audio format.");
        }
        SDL_PauseAudioDevice(dev, 0); /* start audio playing. */
        audioInitialized = true;
    }
}

void _changeStretch(StretchOption newStretch){
    if (newStretch == PixelPerfect) {
        _screenWidth = PicoScreenWidth;
        _screenHeight = PicoScreenHeight;
    }
    else if (newStretch == StretchToFit) {
        _screenWidth = _windowHeight;
        _screenHeight = _windowHeight;
    }
    else if (newStretch == StretchToFill){
        _screenWidth = _windowWidth;
        _screenHeight = _windowHeight; 
    }
    else if (newStretch == PixelPerfectStretch) {
        _screenWidth = _maxNoStretchWidth;
        _screenHeight = _maxNoStretchHeight; 
    }
    else if (newStretch == FourByThreeVertPerfect) {
        _screenWidth = _maxNoStretchHeight * 4 / 3;
        _screenHeight = _maxNoStretchHeight; 
    }
    else if (newStretch == FourByThreeStretch) {
        _screenWidth = _windowHeight * 4 / 3;
        _screenHeight = _windowHeight; 
    }
    

#ifdef __PS3__
    _screenWidth = _screenWidth * screenSizeW / 100;
    _screenHeight = _screenHeight * screenSizeH / 100;
    // The picture goes to the RSX's scaled-image blit as is. The screen size sliders made
    // odd sizes and positions possible (475 wide at x 123 on a 480 TV), and a real PS3 froze
    // on the first frame drawn like that. Keep sizes to multiples of 8, as every size before
    // the sliders was (TV modes are too, so the centred position is a multiple of 4).
    _screenWidth = _screenWidth >= 8 ? _screenWidth & ~7 : 8;
    _screenHeight = _screenHeight >= 8 ? _screenHeight & ~7 : 8;
#endif

    DestR.x = _windowWidth / 2 - _screenWidth / 2;
    DestR.y = _windowHeight / 2 - _screenHeight / 2;
    DestR.w = _screenWidth;
    DestR.h = _screenHeight;
#ifdef __PS3__
    Logger_Write("picture %dx%d at %d,%d in %dx%d\n", DestR.w, DestR.h, DestR.x, DestR.y,
        _windowWidth, _windowHeight);
    screenClearsLeft = 3;  // black borders around the new picture, in both screen buffers
#endif

    SrcR.x = 0;
    SrcR.y = 0;
    SrcR.w = PicoScreenWidth;
    SrcR.h = PicoScreenHeight;

    textureAngle = 0;
    flip = SDL_FLIP_NONE;
}

void Host::setPlatformParams(
    int windowWidth,
    int windowHeight,
    uint32_t sdlWindowFlags,
    uint32_t sdlRendererFlags,
    uint32_t sdlPixelFormat,
    std::string logFilePrefix,
    std::string customBiosLua,
    std::string cartDirectory) 
{
    _windowWidth = windowWidth;
    _windowHeight = windowHeight;
    
    //assume wide screen, height is limiting factor
    int maxNoStretchFactor = _windowHeight / PicoScreenHeight;

    _maxNoStretchWidth = maxNoStretchFactor * PicoScreenWidth;
    _maxNoStretchHeight = maxNoStretchFactor * PicoScreenHeight;

    _screenWidth = _maxNoStretchWidth;
    _screenHeight = _maxNoStretchHeight;

    _windowFlags = sdlWindowFlags;
    _rendererFlags = sdlRendererFlags;
    _pixelFormat = sdlPixelFormat;

    _logFilePrefix = logFilePrefix;
    _customBiosLua = customBiosLua;
    _cartDirectory = cartDirectory;

}


void Host::oneTimeSetup(Audio* audio){
#ifdef __PS3__
    // the PS3 host reads the pads itself (ioPadGetData only reports changes, so two readers would steal events)
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) != 0)
#else
    if (SDL_Init(SDL_INIT_EVERYTHING) != 0)
#endif
    {
        fprintf(stderr, "SDL could not initialize\n");
        return;
    }

    window = SDL_CreateWindow("FAKE-08", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, _windowWidth, _windowHeight, _windowFlags);
	if (!window) 
    { 
        quit = 1;
        return; 
    }
	
	renderer = SDL_CreateRenderer(window, -1, _rendererFlags);
	if (!renderer) 
    { 
        quit = 1;
        return;
    }

    texture = SDL_CreateTexture(renderer, _pixelFormat, SDL_TEXTUREACCESS_STREAMING, PicoScreenWidth, PicoScreenHeight);
    if (!texture)
    {
        fprintf(stderr, "Error creating texture.\n");
        quit = 1;
        return;
    }

    atexit(SDL_Quit);

    _audio = audio;
    audioSetup();

    joystickCount = SDL_NumJoysticks();
    for (int i = 0; i < joystickCount; i++) {
		if (SDL_JoystickOpen(i) == NULL) {
			printf("Failed to open joystick %d!\n", i);
			quit = 1;
		}
    }

    last_time = 0;
    now_time = 0;
    frame_time = 0;
    targetFrameTimeMs = 0;

    currKDown = 0;
    currKHeld = 0;

    loadSettingsIni();
#ifdef __PS3__
    crtEnabled = settingsIni.GetLongValue("settings", "crt", 0) != 0;
    showFps = settingsIni.GetLongValue("settings", "showfps", 0) != 0;
    screenSizeW = clampScreenSize(settingsIni.GetLongValue("settings", "screenw", SCREEN_SIZE_MAX));
    screenSizeH = clampScreenSize(settingsIni.GetLongValue("settings", "screenh", SCREEN_SIZE_MAX));
    cursorSpeed = (int)settingsIni.GetLongValue("settings", "cursorspeed", CURSOR_SPEED_NORMAL);
    if (cursorSpeed < 0 || cursorSpeed >= CURSOR_SPEED_LEVELS) cursorSpeed = CURSOR_SPEED_NORMAL;
#endif

    _changeStretch(stretch);

    scaleX = _screenWidth / (float)PicoScreenWidth;
    scaleY = _screenHeight / (float)PicoScreenHeight;
    mouseOffsetX = DestR.x;
    mouseOffsetY = DestR.y;
}

void Host::oneTimeCleanup(){
#ifdef __PS3__
    settingsIni.SetLongValue("settings", "crt", crtEnabled ? 1 : 0);
    settingsIni.SetLongValue("settings", "showfps", showFps ? 1 : 0);
    settingsIni.SetLongValue("settings", "cursorspeed", cursorSpeed);
    settingsIni.SetLongValue("settings", "screenw", screenSizeW);
    settingsIni.SetLongValue("settings", "screenh", screenSizeH);
#endif
    saveSettingsIni();

    audioCleanup();

#ifdef __PS3__
    crtCleanup();
#endif
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void Host::setTargetFps(int targetFps){
    targetFrameTimeMs = 1000 / targetFps;
#ifdef __PS3__
    pacingFps = targetFps;
#endif
}

void Host::changeStretch(){
    if (stretchKeyPressed && resizekey == YesResize) {
        // consume the press: this runs every frame but 30 fps carts only rescan input
        // every other frame, which would otherwise apply one press twice
        stretchKeyPressed = false;
        StretchOption newStretch = stretch;

        if (stretch == PixelPerfectStretch) {
            newStretch = PixelPerfect;
        }
        else if (stretch == PixelPerfect) {
            newStretch = StretchToFit;
        }
        else if (stretch == StretchToFit) {
            newStretch = StretchToFill;
        }
        else if (stretch == StretchToFill) {
            newStretch = FourByThreeVertPerfect;
        }
        else if (stretch == FourByThreeVertPerfect) {
            newStretch = FourByThreeStretch;
        }
        else if (stretch == FourByThreeStretch) {
            newStretch = PixelPerfectStretch;
        }

        _changeStretch(newStretch);

        stretch = newStretch;
        scaleX = _screenWidth / (float)PicoScreenWidth;
        scaleY = _screenHeight / (float)PicoScreenHeight;
        mouseOffsetX = DestR.x;
        mouseOffsetY = DestR.y;
    }
}

void Host::forceStretch(StretchOption newStretch) {
	_changeStretch(newStretch);
	stretch = newStretch;
	scaleX = _screenWidth / (float)PicoScreenWidth;
	scaleY = _screenHeight / (float)PicoScreenHeight;
	mouseOffsetX = DestR.x;
	mouseOffsetY = DestR.y;
}

bool Host::shouldQuit() {
    return quit == 1;
}

void Host::waitForTargetFps(){
    now_time = SDL_GetTicks();
    frame_time = now_time - last_time;
	last_time = now_time;
#ifdef __PS3__
    // 1000 / fps in whole ms on average (33, 33, 34 for 30 fps), not always rounded down
    uint32_t targetFrameTimeMs = ::targetFrameTimeMs;
    pacingRemainder += 1000 % pacingFps;
    if (pacingRemainder >= pacingFps) {
        pacingRemainder -= pacingFps;
        targetFrameTimeMs++;
    }
#endif


	//sleep for remainder of time
	if (frame_time < targetFrameTimeMs) {
		uint32_t msToSleep = targetFrameTimeMs - frame_time;
        
#ifdef __PS3__
        Uint64 sleepStart = SDL_GetPerformanceCounter();
        SDL_Delay(msToSleep);
        statSleep += SDL_GetPerformanceCounter() - sleepStart;
#else
        SDL_Delay(msToSleep);
#endif

		last_time += msToSleep;
	}
#ifdef __PS3__
    statFrameBegin();
#endif
}


void Host::drawFrame(uint8_t* picoFb, uint8_t* screenPaletteMap, uint8_t drawMode){
    //clear screen to all black
#ifdef __PS3__
    statDrawStart = SDL_GetPerformanceCounter();
    if (screenClearsLeft > 0) {
        screenClearsLeft--;
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
        SDL_RenderClear(renderer);
    }
#else
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
#endif

    SDL_LockTexture(texture, NULL, &pixels, &pitch);

#ifdef __PS3__
    // No SDL_RenderCopyEx on PSL1GHT (see postFlipFunction): apply the flip and rotation
    // modes here. Output pixel (x, y) shows pico pixel (sx0 + x*dxx + y*dyx, sy0 + x*dxy + y*dyy),
    // matching what RenderCopyEx does on the other platforms (its angles are clockwise).
    int sx0 = 0, sy0 = 0, dxx = 1, dyx = 0, dxy = 0, dyy = 1;
    switch (drawMode) {
        case 129: sx0 = 127; dxx = -1; break;                                // flip horizontally
        case 130: sy0 = 127; dyy = -1; break;                                // flip vertically
        case 131: case 134: sx0 = 127; dxx = -1; sy0 = 127; dyy = -1; break; // both flips / 180
        case 133: dxx = 0; dyx = 1; sy0 = 127; dxy = -1; dyy = 0; break;     // 90 clockwise
        case 135: sx0 = 127; dxx = 0; dyx = -1; dxy = 1; dyy = 0; break;     // 270 clockwise
        default: break;
    }
#endif

#ifdef __PS3__
    if (crtTogglePressed) {
        crtTogglePressed = false;
        crtEnabled = !crtEnabled;
    }
    bool crt = crtEnabled;
#endif

    for (int y = 0; y < PicoScreenHeight; y ++){
        for (int x = 0; x < PicoScreenWidth; x ++){
#ifdef __PS3__
            uint8_t c = getPixelNibble(sx0 + x*dxx + y*dyx, sy0 + x*dxy + y*dyy, picoFb);
            if (crt) {
                crtNib[y * 128 + x] = c;
                continue;
            }
#else
            uint8_t c = getPixelNibble(x, y, picoFb);
#endif
            // Apply 0x8F mask per PICO-8 spec: system color indices are masked with 0x8F
            // This maps values like 149 to valid palette indices (149 & 0x8F = 133)
            Color col = _paletteColors[screenPaletteMap[c] & 0x8f];

            // write as a native 32-bit ARGB value so it is correct on big endian (PS3) too
            base = ((Uint8 *)pixels) + (y * pitch) + (4 * x);
            *(Uint32 *)base = ((Uint32)col.Alpha << 24) | ((Uint32)col.Red << 16) | ((Uint32)col.Green << 8) | (Uint32)col.Blue;
        }
    }

    SrcR.x = 0;
    SrcR.y = 0;

    switch(drawMode){
        case 1:
            SrcR.w = 64;
            SrcR.h = PicoScreenHeight;
            textureAngle = 0;
            flip = SDL_FLIP_NONE;
            break;
        case 2:
            SrcR.w = PicoScreenWidth;
            SrcR.h = 64;
            textureAngle = 0;
            flip = SDL_FLIP_NONE;
            break;
        case 3:
            SrcR.w = 64;
            SrcR.h = 64;
            textureAngle = 0;
            flip = SDL_FLIP_NONE;
            break;
        //todo: mirroring
        //case 4,6,7
        case 129:
            SrcR.w = PicoScreenWidth;
            SrcR.h = PicoScreenHeight;
            textureAngle = 0;
            flip = SDL_FLIP_HORIZONTAL;
            break;
        case 130:
            SrcR.w = PicoScreenWidth;
            SrcR.h = PicoScreenHeight;
            textureAngle = 0;
            flip = SDL_FLIP_VERTICAL;
            break;
        case 131:
            SrcR.w = PicoScreenWidth;
            SrcR.h = PicoScreenHeight;
            textureAngle = 0;
            flip = (SDL_RendererFlip)(SDL_FLIP_HORIZONTAL | SDL_FLIP_VERTICAL);
            break;
        case 133:
            SrcR.w = PicoScreenWidth;
            SrcR.h = PicoScreenHeight;
            textureAngle = 90;
            flip = SDL_FLIP_NONE;
            break;
        case 134:
            SrcR.w = PicoScreenWidth;
            SrcR.h = PicoScreenHeight;
            textureAngle = 180;
            flip = SDL_FLIP_NONE;
            break;
        case 135:
            SrcR.w = PicoScreenWidth;
            SrcR.h = PicoScreenHeight;
            textureAngle = 270;
            flip = SDL_FLIP_NONE;
            break;
        default:
            SrcR.w = PicoScreenWidth;
            SrcR.h = PicoScreenHeight;
            textureAngle = 0;
            flip = SDL_FLIP_NONE;
            break;
    }
    
#ifdef __PS3__
    if (crt) {
        if (crtDrawFrame(_paletteColors, screenPaletteMap)) {
            SDL_UnlockTexture(texture);
            statPresentFrame();
            return;
        }
        // no CRT texture: fill the plain one from the decoded frame
        for (int y = 0; y < PicoScreenHeight; y ++){
            for (int x = 0; x < PicoScreenWidth; x ++){
                Color col = _paletteColors[screenPaletteMap[crtNib[y * 128 + x]] & 0x8f];
                *(Uint32 *)(((Uint8 *)pixels) + (y * pitch) + (4 * x)) =
                    ((Uint32)col.Alpha << 24) | ((Uint32)col.Red << 16) | ((Uint32)col.Green << 8) | (Uint32)col.Blue;
            }
        }
    }
    statFrameReady();
    if (showFps) {
        statDrawText((Uint32*)pixels, pitch / 4, SrcR.w, SrcR.h, SrcR.w - 1, 1, 1);
    }
#endif

    postFlipFunction();
}

bool Host::shouldFillAudioBuff(){
    return false;
}

void* Host::getAudioBufferPointer(){
    return nullptr;
}

size_t Host::getAudioBufferSize(){
    return 0;
}

void Host::playFilledAudioBuffer(){
}

bool Host::shouldRunMainLoop(){
    if (shouldQuit()){
        return false;
    }

    return true;
}

const char* Host::logFilePrefix() {
    return _logFilePrefix.c_str();
}

std::string Host::customBiosLua() {
    return _customBiosLua;
}

std::string Host::getCartDirectory() {
    return _cartDirectory;
}

