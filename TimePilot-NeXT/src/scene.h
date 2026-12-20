//-----------------------------------------------------------------------------
// scene.h
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#ifndef TP_SCENE_H
#define TP_SCENE_H

#include "globals.h"
#include "sprite.h"

/* Source coordinates. Two extra entries represent the solid 2x2 shots. */
#define SHOT_GRAY SID_COUNT
#define SHOT_WHITE (SID_COUNT+1)
#define TILE_COUNT (SID_COUNT+2)
#define SHEET_W 384
#define SHEET_H 240
typedef struct {
    Rect dest;
    int x, y, tile;
} Placement;
typedef struct {
    int count;
    Placement item[MAX_OBJECTS];
} Scene;

extern unsigned char sheet[2*SHEET_H][SHEET_W];
extern const Scene *visibleScene;
int sceneInit(void);
void sceneBegin(void);
void sceneAdd(int tile, int x, int y);
void sceneRestore(void);
void sceneDiscard(void);
int sceneCommit(void);
void scenePaint(const Scene *scene, unsigned char *pixels);

#endif
