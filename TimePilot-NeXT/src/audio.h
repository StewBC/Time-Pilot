//-----------------------------------------------------------------------------
// audio.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_AUDIO_H
#define TP_AUDIO_H

#include "tp_types.h"
#include <stdio.h>

void audioCleanup(void);
void audioInit(FILE *logFile);
int16_t audioIsSourcePlaying(int16_t source);
void audioPlaySource(int16_t source);
void audioStopSource(int16_t source);

#endif
