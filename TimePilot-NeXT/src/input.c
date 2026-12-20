//-----------------------------------------------------------------------------
// input.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#include "next.h"
#include "globals.h"

#include "data.h"
#include "input.h"
#include "text.h"
#include <string.h>

/* A complete tap can fall between two callbacks. Keep commands until the
 * next tick and movement/fire until the Mac input sampler runs. */
static unsigned char held[128];
static uint16_t pressed, taps;

uint16_t inputPresses(void) {
    uint16_t result = pressed;
    pressed = 0;
    return result;
}

void inputReset(void) {
    memset(held, 0, sizeof(held));
    keyMask = pressed = taps = rawKey = inputMaskPrev = 0;
}

void inputInGame(void) {
    if(!--readFrameStall) {
        readFrameStall = KEY_READ_RATE;

        inputMask = keyMask | taps;
        taps = 0;
        if(demoAttractMode) {
            if(inputMask) {
                inputMask = INPUT_QUIT;
            } else {
                inputMask = demoAttractBuffer[demoAttractIndex++];
                if(demoAttractIndex == demoAttractLength) {
                    inputMask = INPUT_QUIT;
                }
            }
        }
        inputMaskDebounced = (inputMask ^ inputMaskPrev) & inputMask;
        inputMaskPrev = inputMask;

        if(inputMask & INPUT_MASK_MOVEMENT) {
            int16_t desiredPlayerAngle = playerJoyAngles[inputMask & 15];

            if(desiredPlayerAngle >= 0 && desiredPlayerAngle != playerAngle) {
                desiredPlayerAngle = (desiredPlayerAngle - playerAngle) & 31;
                if(desiredPlayerAngle & 16) {
                    inputMask |= INPUT_ROTATE_LEFT;
                } else {
                    inputMask |= INPUT_ROTATE_RIGHT;
                }
            }
        }

        if(inputMask & INPUT_ROTATE_LEFT) {
            playerAngle = (playerAngle - 1) & 31;
        }

        if(inputMask & INPUT_ROTATE_RIGHT) {
            playerAngle = (playerAngle + 1) & 31;
        }
        // Fire is held so replay playback matches live keyboard behavior.
        if(inputMask & INPUT_FIRE) {
            if(!bulletTimer) {
                bulletTimer = PLAYER_BULLET_FIRE_TIMER;
            }
        }

        if(inputMask & INPUT_QUIT) {
            exitGameMask |= EXIT_USER_QUIT;
        }
    }
}

//-----------------------------------------------------------------------------
// This has auto-repeat on the debounced directtion keys
void inputInUI(void) {
    inputMask = keyMask | taps;
    taps = 0;

    // This is 1-shot
    inputMaskDebounced = (inputMask ^ inputMaskPrev) & inputMask;
    // This is an auto-repeat mask
    inputMaskRepeat = inputMask;

    if(inputMask & inputMaskPrev) {
        if(inputRepeatRate) {
            inputMaskRepeat &= ~inputMaskPrev;
            inputRepeatRate--;
        } else {
            inputRepeatRate = INPUT_REPEAT_RATE;
        }
    } else {
        inputRepeatRate = INPUT_REPEAT_RATE;
    }

    // This is used to 1-shot and auto-repeat the input
    inputMaskPrev = inputMask;
}

//-----------------------------------------------------------------------------
static uint16_t keyBit(unsigned char key) {
    if(key >= 'a' && key <= 'z') key -= 32;
    switch(key) {
    case '[': return INPUT_ROTATE_LEFT;
    case ']': return INPUT_ROTATE_RIGHT;
    case 28: case 'A': return INPUT_LEFT;
    case 29: case 'D': return INPUT_RIGHT;
    case 30: case 'W': return INPUT_UP;
    case 31: case 'S': return INPUT_DOWN;
    case '1': case ' ': return INPUT_FIRE;
    case '2': return INPUT_2P;
    case 'P': return INPUT_PAUSE;
    case 27: return INPUT_QUIT;
    }
    return 0;
}

void inputKeyDown(unsigned char key) {
    uint16_t bit;
    if(key >= sizeof(held) || held[key]) return;
    held[key] = 1;
    rawKey = key;
    bit = keyBit(key);
    keyMask |= bit;
    pressed |= bit;
    taps |= bit & (INPUT_MASK_MOVEMENT | INPUT_FIRE);
}

void inputKeyUp(unsigned char key) {
    int i;
    if(key >= sizeof(held)) return;
    held[key] = 0;
    /* Arrows and WASD can be down together. */
    keyMask = 0;
    for(i = 0; i < sizeof(held); i++) {
        if(held[i]) keyMask |= keyBit(i);
    }
}
