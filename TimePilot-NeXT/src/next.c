//-----------------------------------------------------------------------------
// next.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#include "next.h"
#include "globals.h"
#include "update.h"
#include <string.h>

unsigned char baseAddr[SCREENW * SCREENH];

void nextSetRect(Rect *r, int left, int top, int right, int bottom) {
    r->left = left;
    r->top = top;
    r->right = right;
    r->bottom = bottom;
}

void nextOffsetRect(Rect *r, int dx, int dy) {
    r->left += dx;
    r->top += dy;
    r->right += dx;
    r->bottom += dy;
}

void nextFillNoUpdate(int x, int y, int width, int height, uint16_t shade) {
    for(; height > 0; height--, y++) {
        memset(baseAddr + y * SCREENW + x, shade, width);
    }
}

void nextFill(int x, int y, int width, int height, uint16_t shade) {
    Rect r;
    if(x < 0) {
        width += x;
        x = 0;
    }
    if(y < 0) {
        height += y;
        y = 0;
    }
    if(x + width > SCREENW) width = SCREENW - x;
    if(y + height > SCREENH) height = SCREENH - y;
    if(width <= 0 || height <= 0) return;
    nextFillNoUpdate(x, y, width, height, shade);
    nextSetRect(&r, x, y, x + width, y + height);
    addRectToUpdate(&r);
}

/* The Window Server needs the whole image, including on exposure. */
unsigned char packedFrame[SCREENH * (SCREENW / 4)];

int nextUpdate(void) {
    int i, y, count = getUpdateRectCount();
    Rect r;
    for(i = 0; i < count; i++) {
        getUpdateRect(i, &r);
        for(y = r.top; y < r.bottom; y++) {
            const unsigned char *s = baseAddr + y * SCREENW + r.left;
            unsigned char *d = packedFrame + (y * SCREENW + r.left) / 4;
            int n = (r.right - r.left) / 4;
            while(n--) {
                *d++ = (s[0] << 6) | (s[1] << 4) | (s[2] << 2) | s[3];
                s += 4;
            }
        }
    }
    clearUpdate();
    return count;
}
