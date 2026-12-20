//-----------------------------------------------------------------------------
// input.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_INPUT_H
#define TP_INPUT_H

#include "tp_types.h"

uint16_t inputPresses(void);
void inputReset(void);
void inputInGame(void);
void inputInUI(void);
void inputKeyDown(unsigned char key);
void inputKeyUp(unsigned char key);

#endif
