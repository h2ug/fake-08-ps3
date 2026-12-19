#include "doctest.h"

#include "../source/Input.h"
#include "../source/PicoRam.h"
#include "../source/hostVmShared.h"

TEST_CASE("Input with more than one player") {
    PicoRam* memory = new PicoRam();
    memory->Reset();
    Input* input = new Input(memory);

    uint8_t others[7] = {0};

    SUBCASE("player 2 starts with nothing pressed") {
        input->SetState(0, 0, others);
        CHECK_FALSE(input->btn(0, 1));
        CHECK_FALSE(input->btnp(0, 1));
        CHECK_EQ(input->btn(), 0);
    }
    SUBCASE("player 2 buttons are separate from player 1") {
        others[0] = P8_KEY_RIGHT | P8_KEY_X;
        input->SetState(P8_KEY_LEFT, P8_KEY_LEFT, others);

        CHECK(input->btn(0, 0));
        CHECK_FALSE(input->btn(1, 0));
        CHECK_FALSE(input->btn(5, 0));

        CHECK(input->btn(1, 1));
        CHECK(input->btn(5, 1));
        CHECK_FALSE(input->btn(0, 1));

        // btn(i) is player 1
        CHECK(input->btn(0));
        CHECK_FALSE(input->btn(1));
    }
    SUBCASE("btn() with no arguments has player 2 in bits 8-15") {
        others[0] = P8_KEY_O;
        input->SetState(P8_KEY_UP, P8_KEY_UP, others);

        CHECK_EQ(input->btn(), P8_KEY_UP | (P8_KEY_O << 8));
        CHECK_EQ(input->btnp(), P8_KEY_UP | (P8_KEY_O << 8));
    }
    SUBCASE("player 2 btnp fires on the first frame only") {
        others[0] = P8_KEY_X;
        input->SetState(0, 0, others);
        CHECK(input->btnp(5, 1));

        input->SetState(0, 0, others);
        CHECK(input->btn(5, 1));
        CHECK_FALSE(input->btnp(5, 1));

        others[0] = 0;
        input->SetState(0, 0, others);
        CHECK_FALSE(input->btn(5, 1));

        others[0] = P8_KEY_X;
        input->SetState(0, 0, others);
        CHECK(input->btnp(5, 1));
    }
    SUBCASE("player 2 btnp repeats after 15 frames, like player 1") {
        others[0] = P8_KEY_DOWN;
        input->SetState(P8_KEY_DOWN, P8_KEY_DOWN, others);
        for (int f = 2; f <= 15; f++) {
            input->SetState(0, P8_KEY_DOWN, others);
        }
        CHECK(input->btnp(3, 0));
        CHECK(input->btnp(3, 1));
    }
    SUBCASE("player 2 has no pause button") {
        others[0] = P8_KEY_PAUSE;
        input->SetState(0, 0, others);
        CHECK_FALSE(input->btn(6, 1));
    }
    SUBCASE("buttons of players 1-8 go to 0x5f4c-0x5f53") {
        others[0] = P8_KEY_X;
        others[6] = P8_KEY_LEFT;
        input->SetState(P8_KEY_O, P8_KEY_O, others);

        CHECK_EQ(memory->hwState.buttonStates[0], P8_KEY_O);
        CHECK_EQ(memory->hwState.buttonStates[1], P8_KEY_X);
        CHECK_EQ(memory->hwState.buttonStates[7], P8_KEY_LEFT);
        CHECK(input->btn(0, 7));
    }
    SUBCASE("no list of other players means they are all released") {
        others[0] = P8_KEY_X;
        input->SetState(0, 0, others);
        CHECK(input->btn(5, 1));

        input->SetState(0, 0);
        CHECK_FALSE(input->btn(5, 1));
        CHECK_EQ(memory->hwState.buttonStates[1], 0);
    }
    SUBCASE("out of range button or player is not pressed") {
        others[0] = 0x3F;
        input->SetState(0xFF, 0xFF, others);
        CHECK_FALSE(input->btn(8, 1));
        CHECK_FALSE(input->btn(0, 8));
        CHECK_FALSE(input->btnp(255, 0));
    }

    delete input;
    delete memory;
}
