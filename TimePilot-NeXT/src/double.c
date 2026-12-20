//-----------------------------------------------------------------------------
// double.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#include "globals.h"
#include "double.h"

/* A B C D -> AA BB CC DD. Build the table in memory byte order so
 * the same word stores work on both the host and the big-endian N1100. */
static unsigned short twice[256];

void initDouble(void)
{
    int i;
    for (i = 0; i < 256; ++i) {
        unsigned char *p = (unsigned char *)(twice + i);
        p[0] = (i >> 6) * 80 + ((i >> 4) & 3) * 5;
        p[1] = ((i >> 2) & 3) * 80 + (i & 3) * 5;
    }
}

void packDouble(const unsigned char *pixels, const struct Dirty *r,
                unsigned short *out, int strideWords)
{
    int y, words = (r->right - r->left) / 4;
    for (y = r->top; y < r->bottom; ++y) {
        const unsigned char *p = pixels + y * SCREENW + r->left;
        int n = words;
        while (n--) {
            unsigned short value = twice[(p[0] << 6) | (p[1] << 4) |
                                         (p[2] << 2) | p[3]];
            out[strideWords] = value;
            *out++ = value;
            p += 4;
        }
        if (y + 1 < r->bottom) out += 2*strideWords - words;
    }
}
