//-----------------------------------------------------------------------------
// audio.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#include "tigr.h"
#include "globals.h"

#include "audio.h"

#include <stdio.h>

//-----------------------------------------------------------------------------
void audioCleanup() {
    audioIsInit = 0;
    alutExit();
}

//-----------------------------------------------------------------------------
void audioConfigSource(int16_t source, int16_t flag, int16_t state) {
    if(audioSourceHandles[source]) {
        alSourcei(audioSourceHandles[source], flag , state);
    }
}

//-----------------------------------------------------------------------------
void audioInit() {
#ifdef __EMSCRIPTEN__
    // The Web Audio shim has a void alutInit and no ALUT error API.
    alutInit(0, 0);
#else
    if (alutInit(0, 0) == AL_FALSE) {
        ALenum error = alutGetError();
        printf("ALUT Init Failed: %s\n", alutGetErrorString(error));
        return;
    }
    printf("Audio Initialized successfully!\n");
#endif

    audioIsInit = 1;
}

//-----------------------------------------------------------------------------
int16_t audioIsSourcePlaying(int16_t source) {
#ifdef __EMSCRIPTEN__
    ALuint state = AL_STOPPED;
#else
    ALint state = AL_STOPPED;
#endif
    if(audioSourceHandles[source]) {
        alGetSourcei(audioSourceHandles[source], AL_SOURCE_STATE, &state);
    }
    return state == AL_PLAYING;
}

//-----------------------------------------------------------------------------
void audioPlaySource(int16_t source) {
    // It works to send a 0 sample but it feels wrong
    if(audioSourceHandles[source]) {
        alSourcePlay(audioSourceHandles[source]);
    }
}

//-----------------------------------------------------------------------------
void audioStopSource(int16_t source) {
    // It works to send a 0 sample but it feels wrong
    if(audioSourceHandles[source]) {
        alSourceStop(audioSourceHandles[source]);
    }
}
