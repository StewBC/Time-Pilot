//-----------------------------------------------------------------------------
// double.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_DOUBLE_H
#define TP_DOUBLE_H

struct Dirty {
    int left, top, right, bottom;
};

#define WIDTH2 (2 * SCREENW)
#define HEIGHT2 (2 * SCREENH)
#define STRIDE2 (WIDTH2 / 4)
#define BYTES2 (STRIDE2 * HEIGHT2)

/* Horizontal edges are aligned to four source pixels. Output stride
 * counts 16-bit words. One word holds four doubled source pixels. */
void initDouble(void);
void packDouble(const unsigned char *pixels, const struct Dirty *r,
                unsigned short *out, int strideWords);

#endif
