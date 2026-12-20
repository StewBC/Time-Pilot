//-----------------------------------------------------------------------------
// things.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_THINGS_H
#define TP_THINGS_H

#include "tp_types.h"

uint16_t thingsAdd(uint16_t Y);
void thingsSortAndCollide(void);

#endif
