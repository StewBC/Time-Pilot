//-----------------------------------------------------------------------------
// bands.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_BANDS_H
#define TP_BANDS_H

/* Coordinates are in source pixels. Each doubled row contains width/2
 * bytes. Two rows together occupy exactly width bytes. */
typedef struct {
    int left, width;
    int top, bottom;
    unsigned short *pixels;
} DisplayBand;

extern DisplayBand playBand, scoreBand;

void bandsInit(void);
int bandsUpdate(void);

#endif
