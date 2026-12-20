//-----------------------------------------------------------------------------
// next.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_NEXT_H
#define TP_NEXT_H

#include "tp_types.h"

/* Top-left origin. Right and bottom are exclusive. */
typedef struct { int16_t v, h; } Point;
typedef struct { int16_t top, left, bottom, right; } Rect;

extern unsigned char baseAddr[];

void nextSetRect(Rect *r, int left, int top, int right, int bottom);
void nextOffsetRect(Rect *r, int dx, int dy);
void nextFill(int x, int y, int width, int height, uint16_t shade);
void nextFillNoUpdate(int x, int y, int width, int height, uint16_t shade);
extern unsigned char packedFrame[];
int nextUpdate(void);

#endif
