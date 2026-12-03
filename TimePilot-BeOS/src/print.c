//-----------------------------------------------------------------------------
// print.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#include "beos.h"
#include "globals.h"

#include "data.h"
#include "print.h"
#include "sprite.h"
#include "update.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

//-----------------------------------------------------------------------------
void printXY(int32_t X, int32_t Y, uint32_t flags, uint32_t color, const char *fmt, ...) {
    va_list args;
    Rect textRect;
    char *c;
    uint32_t length;

    va_start(args, fmt);
    c = printBuffer;
    length = (uint32_t)vsprintf(printBuffer, fmt, args);

    if(flags) {
        if(flags & PF_CENTRE_X) {
            X += (SCOL / 2) - (length / 2);
        }
        if(flags & PF_CENTRE_Y) {
            Y += SROW / 2;
        }
        if(flags & PF_RIGHT) {
            X += SCOL - length;
        }
    }
    va_end(args);

    // Find the rectangle that encloses all text
    textRect.top = Y * SROWH;
    textRect.left = X * SCOLW;
    textRect.bottom = Y * SROWH + SCOLW;
    textRect.right = (X + length) * SCOLW;
    addRectToUpdate(&textRect);

    // Render the text as sprites
    while(*c) {
        spriteShowTextUnclipped(spritePtrs[(*c - ' ') & 127], &textRect, beosRepeatColor(color & 0x0f));
        textRect.left += SCOLW;
        c++;
    }
}

//-----------------------------------------------------------------------------
void debugLog(const char *fmt, ...) {
    static int dbgy = 0;
    static int dbcntr = 0;
    static char dbgBuf[SCOL + 1];
    va_list args;
    uint32_t length;

    va_start(args, fmt);
    length = (uint32_t)vsprintf(printBuffer, fmt, args);
    length = (uint32_t)sprintf(dbgBuf, "%d %s", dbcntr++, printBuffer);

    beosFill(0, dbgy * SROWH, length * SCOLW, SROWH, TP_COLOR_SKY0 + activeSky);
    printXY(0, dbgy, 0, TP_COLOR_CYAN, (char *) dbgBuf);

    if(++dbgy == SROW) {
        dbgy = 0;
    }
    va_end(args);
}
