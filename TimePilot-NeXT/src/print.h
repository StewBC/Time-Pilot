//-----------------------------------------------------------------------------
// print.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_PRINT_H
#define TP_PRINT_H

#include "tp_types.h"

enum PRINT_FLAGS {
    PF_NONE = 0,
    PF_CENTRE_X = 0x0001,
    PF_CENTRE_Y = 0x0002,
    PF_CENTRE = PF_CENTRE_X | PF_CENTRE_Y,
    PF_RIGHT = 0x0004,
};

void printXY(int16_t X, int16_t Y, uint16_t flags, uint16_t color, const char *text);

#endif
