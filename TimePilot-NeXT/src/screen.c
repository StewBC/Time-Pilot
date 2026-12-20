//-----------------------------------------------------------------------------
// screen.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#include "next.h"
#include "globals.h"

#include "data.h"
#include "draw.h"
#include "erase.h"
#include "print.h"
#include "screen.h"
#include "update.h"

#include <stdlib.h>

//-----------------------------------------------------------------------------
// The coordinates are in cols and rows (so 40x25 as I write this)
void screenClearSection(uint16_t X, uint16_t Y, uint16_t W, uint16_t H, uint16_t color) {
    nextFill(X * SCOLW, Y * SROWH, W * SCOLW, H * SROWH, color);
}

//-----------------------------------------------------------------------------
uint16_t screenClips(int16_t X) {
    uint16_t clipsMask;

    clipsMask = 0;
    if(activeMinY[X] < 0) {
        if(activeMaxY[X] < 0) {
            return ACTIVEFLAGS_CLIPMASK; // off-screen at top
        }
        clipsMask = ACTIVEFLAGS_CLIPTY; // top clip
    }

    if(activeMaxY[X] > SCREEN_PLAYAREA_BOTTOM) {
        if(activeMinY[X] >= SCREEN_PLAYAREA_BOTTOM) {
            return ACTIVEFLAGS_CLIPMASK; // off screen at bottom
        }
        clipsMask = ACTIVEFLAGS_CLIPBY; // bottom clip
    }

    if(activeMinX[X] < 0) {
        if(activeMaxX[X] < 0) {
            return ACTIVEFLAGS_CLIPMASK; // off screen on left
        }
        return clipsMask | ACTIVEFLAGS_CLIPLX; // left clip
    }

    if(activeMaxX[X] > SCREEN_PLAYAREA_RIGHT) {
        if(activeMinX[X] >= SCREEN_PLAYAREA_RIGHT) {
            return ACTIVEFLAGS_CLIPMASK;
        }
        return clipsMask | ACTIVEFLAGS_CLIPRX; // right clip
    }

    return clipsMask;
}

//-----------------------------------------------------------------------------
void screenDrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1) {
    int16_t dx, dy, sx, sy, err, e2;

    dx = abs(x1 - x0);
    sx = x0 < x1 ? 1 : -1;
    dy = -abs(y1 - y0);
    sy = y0 < y1 ? 1 : -1;
    err = dx + dy;
    while(1) {
        screenSetColPixel(x0, y0);
        if(x0 == x1 && y0 == y1)
            break;
        e2 = 2 * err;
        if(e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if(e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

//-----------------------------------------------------------------------------
void screenSetColPixel(int16_t x0, int16_t y0) {
    Rect updateRect;

    nextFillNoUpdate(x0 * SCOLW, y0 * SROWH, SCOLW, SROWH, TP_COLOR_DARK_GRAY);
    nextSetRect(&updateRect, x0 * SCOLW, y0 * SROWH, (x0 + 1) * SCOLW, (y0 + 1) * SROWH);
    addRectToUpdateUnmerged(&updateRect);
}

//-----------------------------------------------------------------------------
/* Each warp picture and its following blank last two Mac ticks. */
int screenTimeWarpTick(int tick) {
    static int i;
    int16_t x, l, f;
    if(!tick) i = 0;
    if(tick & 1) return 1;
    if(tick & 2) {
        eraseSprites();
        screenClearSection(1, PLAYER_Y / SROWH, 26, 2, drawBackgroundColor);
        return 1;
    }
    if(timeWarpDrawScript[i] < 0) return 0;
    while((x = timeWarpDrawScript[i++]) >= 0) {
        l = timeWarpDrawScript[i++];
        f = timeWarpDrawScript[i++];
        while(l--) {
            char pair[3];
            pair[0] = 96 + f;
            pair[1] = pair[0] + (f == 3);
            pair[2] = 0;
            printXY(timeWarpDrawX[x], PLAYER_Y / SROWH, 0, TP_COLOR_WHITE, pair);
            pair[0] += 5;
            pair[1] += 5;
            printXY(timeWarpDrawX[x++], PLAYER_Y / SROWH + 1, 0, TP_COLOR_WHITE, pair);
        }
    }
    drawThing(0);
    return 1;
}

/* Walk the perimeter counterclockwise from the top centre, one ray per tick. */
int screenWipeTick(int tick) {
    int left = PLAYFIELDW / 2 - 1, right = left + 1;
    int mid = PLAYFIELDH / 2, last = PLAYFIELDH - 1;
    if(tick <= left)
        screenDrawLine(left, mid, left - tick, 0);
    else if((tick -= left) <= last)
        screenDrawLine(left, mid, 0, tick);
    else if((tick -= last) <= left)
        screenDrawLine(left, mid, tick, last);
    else if((tick -= left) <= right)
        screenDrawLine(right, mid, left + tick, last);
    else if((tick -= right) <= last)
        screenDrawLine(right, mid, PLAYFIELDW - 1, last - tick);
    else if((tick -= last) <= left)
        screenDrawLine(right, mid, PLAYFIELDW - 1 - tick, 0);
    else {
        /* Clear before the next scene draws, without a hold on gray. */
        screenClearSection(0, 0, PLAYFIELDW, PLAYFIELDH, TP_COLOR_BLACK);
        return 0;
    }
    return 1;
}
