//-----------------------------------------------------------------------------
// tp_types.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_TYPES_H
#define TP_TYPES_H

/* NeXT cc 2.5.8 predates stdint.h. */
#include <limits.h>
#if CHAR_BIT != 8 || USHRT_MAX != 65535 || UINT_MAX != 4294967295U
#error Time Pilot requires 8-bit bytes, 16-bit shorts and 32-bit ints
#endif

typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;

#endif
