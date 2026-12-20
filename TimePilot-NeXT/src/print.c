//-----------------------------------------------------------------------------
// print.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

/* The game passes finished labels and scores. No variadic formatter needed. */
#include "globals.h"
#include "print.h"
#include "sprite.h"
#include "update.h"
#include <string.h>

void printXY(int16_t X, int16_t Y, uint16_t flags, uint16_t color, const char *text) {
    Rect textRect;
    int length = strlen(text);
    if(flags & PF_CENTRE_X) X += SCOL / 2 - length / 2;
    if(flags & PF_CENTRE_Y) Y += SROW / 2;
    if(flags & PF_RIGHT) X += SCOL - length;
    if(Y < 0 || Y >= SROW || X >= SCOL || X + length <= 0) return;
    if(X < 0) {
        text -= X;
        length += X;
        X = 0;
    }
    if(length > SCOL - X) length = SCOL - X;
    nextSetRect(&textRect, X * SCOLW, Y * SROWH, (X + length) * SCOLW, (Y + 1) * SROWH);
    addRectToUpdate(&textRect);
    while(length-- > 0) {
        int id = *text++ - ' ';
        if(id >= 0 && id < SID_ASTRO0) {
            spriteShowTextUnclipped(&sprites[id], &textRect, color);
        }
        textRect.left += SCOLW;
    }
}
