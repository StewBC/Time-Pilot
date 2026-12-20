//-----------------------------------------------------------------------------
// bands.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

/* Keep the two halves of the 2x display tightly packed so each can
 * be sent in a single NXDrawBitmap call, including on exposure. */
#include "globals.h"
#include "update.h"
#include "double.h"
#include "bands.h"

#define FIELD SCREEN_PLAYAREA_RIGHT
#define PANEL (SCREENW - FIELD)
static unsigned short playPixels[FIELD * SCREENH / 2];
static unsigned short scorePixels[PANEL * SCREENH / 2];
DisplayBand playBand = {0, FIELD, SCREENH, 0, playPixels};
DisplayBand scoreBand = {FIELD, PANEL, SCREENH, 0, scorePixels};

void bandsInit(void)
{
    initDouble();
}

static void packPart(DisplayBand *band, const Rect *r)
{
    struct Dirty box;
    int stride = band->width / 4;
    int right = band->left + band->width;
    box.left = r->left < band->left ? band->left : r->left;
    box.right = r->right > right ? right : r->right;
    box.top = r->top;
    box.bottom = r->bottom;
    if (box.left >= box.right || box.top >= box.bottom) return;
    if (box.top < band->top) band->top = box.top;
    if (box.bottom > band->bottom) band->bottom = box.bottom;
    packDouble(baseAddr, &box, band->pixels + 2*box.top*stride +
               (box.left - band->left)/4, stride);
}

int bandsUpdate(void)
{
    int i, count = getUpdateRectCount();
    Rect r;
    playBand.top = scoreBand.top = SCREENH;
    playBand.bottom = scoreBand.bottom = 0;
    for (i = 0; i < count; ++i) {
        getUpdateRect(i, &r);
        if (r.left < FIELD) packPart(&playBand, &r);
        if (r.right > FIELD) packPart(&scoreBand, &r);
    }
    clearUpdate();
    return count;
}
