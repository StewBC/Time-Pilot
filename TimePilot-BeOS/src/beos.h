//-----------------------------------------------------------------------------
// beos.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#pragma once

#include "be_types.h"

#define UNUSED(x) ((void)(x))

typedef struct {
    int32_t top;
    int32_t left;
    int32_t bottom;
    int32_t right;
} Rect;

typedef struct {
    int32_t v;
    int32_t h;
} Point;

typedef int *WindowPtr;
typedef const uint32_t *Handle;

void beosAnimatePalette();
void beosBeginPlayfieldFrame(void);
void beosTransitionFill(const Rect *rect, uint32_t color);
void beosBlitToScreen(Rect *srcCopyRect);
void beosCleanup();
void beosClearScreen();
void beosFill(int32_t X, int32_t Y, int32_t W, int32_t H, uint32_t color);
void beosHideMenuBar(void);
int32_t beosInit();
uint8_t beosMapColor(uint32_t logicalColor);
uint32_t beosRepeatColor(uint32_t logicalColor);
unsigned char *beosScreenAddress(void);
void beosSetPaletteFromResource(int32_t res_id);
int32_t beosSetScale(int32_t scale);
int32_t beosShowErrorDialog(const char *errorMessage);
void beosShowMenuBar(void);
int32_t beosTrackDynamicRect(const Rect *rect);
void beosUpdate(WindowPtr screen);
