//-----------------------------------------------------------------------------
// sprite.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

/*
 * Time Pilot sprite drawing, adapted from Mick's 1995 Mac routines
 * and Stefan Wessels' 2024 port. The generated table owns the runs.
 */
#include "globals.h"
#include "sprite.h"
#include "erase.h"
#include "update.h"
#include <string.h>

const Rect spriteClipRect = {0, 0, SCREEN_PLAYAREA_BOTTOM, SCREEN_PLAYAREA_RIGHT};

enum { END_SHAPE_TOKEN, LINE_START_TOKEN, DRAW_PIXELS_TOKEN, SKIP_PIXELS_TOKEN };

/* Mac tokens have a one-byte opcode followed by a big-endian 24-bit count.
 * Read bytes so the same data works on the host and the 68040. */
static int tokenCount(const unsigned char *p) {
    return (p[1] << 16) | (p[2] << 8) | p[3];
}

static void drawRuns(const tSpriteInfo *sprite, const Rect *dest, const Rect *clip, int ink) {
    const unsigned char *p = sprite->spriteData;
    int y = dest->top;
    while(*p == LINE_START_TOKEN && y < clip->bottom) {
        const unsigned char *end = p + 4 + tokenCount(p);
        int x = dest->left;
        p += 4;
        if(y >= clip->top) {
            while(p < end && x < clip->right) {
                int op = *p;
                int count = tokenCount(p);
                p += 4;
                if(op == DRAW_PIXELS_TOKEN) {
                    int left = x < clip->left ? clip->left : x;
                    int right = x + count > clip->right ? clip->right : x + count;
                    if(left < right) {
                        unsigned char *out = baseAddr + y * SCREENW + left;
                        if(ink < 0) {
                            memcpy(out, p + (left - x), right - left);
                        } else {
                            /* Every visible font pixel is white. */
                            memset(out, ink, right - left);
                        }
                    }
                    p += (count + 3) & ~3;
                }
                x += count;
            }
        }
        p = end;
        y++;
    }
}

static void drawClipped(const tSpriteInfo *sprite, Point location, int moving) {
    Rect dest = sprite->spriteRect;
    Rect visible;
    nextOffsetRect(&dest, location.h, location.v);
    visible = dest;
    if(visible.left < spriteClipRect.left) visible.left = spriteClipRect.left;
    if(visible.top < spriteClipRect.top) visible.top = spriteClipRect.top;
    if(visible.right > spriteClipRect.right) visible.right = spriteClipRect.right;
    if(visible.bottom > spriteClipRect.bottom) visible.bottom = spriteClipRect.bottom;
    if(visible.left >= visible.right || visible.top >= visible.bottom) return;
    if(moving) rememberSprite(&visible);
    addRectToUpdate(&visible);
    drawRuns(sprite, &dest, &visible, -1);
}

void spriteDraw(const tSpriteInfo *sprite, Point location) {
    drawClipped(sprite, location, 0);
}

void spriteDrawMoving(const tSpriteInfo *sprite, Point location) {
    drawClipped(sprite, location, 1);
}

/* Score-panel sprites can lie outside the playfield. */
void spriteDrawUnclipped(const tSpriteInfo *sprite, Rect *dest) {
    addRectToUpdate(dest);
    drawRuns(sprite, dest, dest, -1);
}

void spriteShowTextUnclipped(const tSpriteInfo *sprite, Rect *dest, uint16_t shade) {
    drawRuns(sprite, dest, dest, shade);
}
