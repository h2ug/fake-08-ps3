#pragma once

#include <stdint.h>
#include "PicoRam.h"

#define PICO_PLAYERS 8

class Input{
    PicoRam* _memory;
	// one entry per player (0 = player 1)
	uint8_t _currentKDown[PICO_PLAYERS];
    uint8_t _currentKHeld[PICO_PLAYERS];

	uint16_t _framesHeld[PICO_PLAYERS][8];

	void setPlayerState(int p, uint8_t kdown, uint8_t kheld);

    int16_t _mouseX;
    int16_t _mouseY;
    uint8_t _mouseBtnState;
	bool _kbDown;
	std::string _kbKey;
	
    public:
    Input(PicoRam* memory);
    // Player 1's buttons; otherPlayersHeld (players 2-8, 7 entries) may be null: all released.
    // Presses for players 2-8 are worked out here from what they held last time.
    void SetState(uint8_t kdown, uint8_t kheld, const uint8_t* otherPlayersHeld = nullptr);
    void SetMouse(int16_t mouseX, int16_t mouseY, uint8_t mouseBtnState);
	
    void SetKeyboard(bool kbdown, std::string kbkey);

	// bitfield of players 1 and 2, as in PICO-8: player 1 in bits 0-7, player 2 in bits 8-15
	uint16_t btn();
    uint16_t btnp();

    bool btn(uint8_t i);
    bool btnp(uint8_t i);

	bool btn(uint8_t i, uint8_t p);
    bool btnp(uint8_t i, uint8_t p);

    int16_t getMouseX();
    int16_t getMouseY();
    uint8_t getMouseBtnState();
	
    bool getKeyDown();
	const char* getKey();
};