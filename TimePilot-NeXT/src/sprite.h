//-----------------------------------------------------------------------------
// sprite.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_SPRITE_H
#define TP_SPRITE_H

#include "next.h"
#include "resids.h"

typedef struct {
    Rect spriteRect;
    const unsigned char *spriteData;
} tSpriteInfo;

extern const tSpriteInfo sprites[SID_COUNT];
extern const Rect spriteClipRect;

void spriteDraw(const tSpriteInfo *sprite, Point location);
void spriteDrawMoving(const tSpriteInfo *sprite, Point location);
void spriteDrawUnclipped(const tSpriteInfo *sprite, Rect *dest);
void spriteShowTextUnclipped(const tSpriteInfo *sprite, Rect *dest, uint16_t shade);

#endif
