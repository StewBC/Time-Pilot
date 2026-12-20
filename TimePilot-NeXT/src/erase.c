//-----------------------------------------------------------------------------
// erase.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#include "next.h"
#include "globals.h"

/* Save the actual clipped footprints. After a collision or a skipped draw
 * the object slot can already hold a different sprite or be gone. */
static Rect painted[MAX_OBJECTS];
static int count;

void rememberSprite(const Rect *r) {
    painted[count++] = *r;
}

void eraseSprites(void) {
    while(count) {
        const Rect *r = &painted[--count];
        nextFill(r->left, r->top, r->right - r->left, r->bottom - r->top,
                 drawBackgroundColor);
    }
}
