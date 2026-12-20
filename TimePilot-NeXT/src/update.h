//-----------------------------------------------------------------------------
// update.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

//
//      File: update.h
//
//      This file is the header for update.c.
//
//      2/18/95 -- Created by Mick
//      8/11/24 -- Marginally changed for TimePilot by Stefan Wessels
//

#ifndef TP_UPDATE_H
#define TP_UPDATE_H

#include "next.h"

extern void clearUpdate(void);
extern void addRectToUpdate(Rect * inUpdateRect);
extern void addRectToUpdateUnmerged(Rect * inUpdateRect);
extern uint32_t getUpdateRectCount(void);
extern void getUpdateRect(uint32_t inRectIndex, Rect * outUpdateRect);
extern void setUpdateRectLimit(uint32_t inRectLimit);
extern void adjustRect(Rect * ioRect);

#endif
