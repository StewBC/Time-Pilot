//-----------------------------------------------------------------------------
// scene.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

/* A sheet pixel contains two identical four-bit gray/alpha samples.
 * Preserve opaque black and transparent holes as distinct values. */
#include <string.h>
#include "scene.h"
#include "erase.h"
#include "update.h"

unsigned char sheet[2*SHEET_H][SHEET_W];
static Rect tiles[TILE_COUNT];
static Scene scenes[2], *building;
const Scene *visibleScene;
static int pending;

/* Decode onto a spare shade before gameStart to locate transparent pixels. */
int sceneInit(void)
{
    int i, x = 0, y = 0, row = 0;
    for(i = SID_ASTRO0; i < TILE_COUNT; ++i) {
        Rect r;
        int u, v;
        if(i < SID_COUNT) {
            r = sprites[i].spriteRect;
            if(r.left || r.top || r.right > SCREENW || r.bottom > SCREENH) return 0;
            nextFillNoUpdate(0, 0, r.right, r.bottom, 255);
            spriteDrawUnclipped(&sprites[i], &r);
            clearUpdate();
        } else {
            nextSetRect(&r, 0, 0, 2, 2);
            nextFillNoUpdate(0, 0, 2, 2, i == SHOT_WHITE ? TP_COLOR_WHITE : TP_COLOR_RED);
        }
        if(x + r.right > SHEET_W) {
            y += row;
            x = row = 0;
        }
        if(y + r.bottom > SHEET_H) return 0;
        nextSetRect(&tiles[i], x, y, x+r.right, y+r.bottom);
        for(v = 0; v < r.bottom; ++v) {
            for(u = 0; u < r.right; ++u) {
                int gray = baseAddr[v*SCREENW+u];
                int pair = gray == 255 ? 0 : (gray*4+3)*17;
                sheet[2*(y+v)][x+u] = sheet[2*(y+v)+1][x+u] = pair;
            }
        }
        x += r.right;
        if(row < r.bottom) row = r.bottom;
    }
    memset(baseAddr, 0, SCREENW*SCREENH);
    return 1;
}

void sceneBegin(void)
{
    building = visibleScene == scenes ? scenes+1 : scenes;
    building->count = 0;
    pending = 1;
}

void sceneAdd(int tile, int x, int y)
{
    const Rect *r = &tiles[tile];
    int l = x < 0 ? 0 : x, t = y < 0 ? 0 : y;
    int right = x + r->right - r->left, bottom = y + r->bottom - r->top;
    Placement *p;
    if(right > SCREEN_PLAYAREA_RIGHT) right = SCREEN_PLAYAREA_RIGHT;
    if(bottom > SCREEN_PLAYAREA_BOTTOM) bottom = SCREEN_PLAYAREA_BOTTOM;
    if(l >= right || t >= bottom) return;
    /* drawThing emits at most one placement per game object. */
    p = &building->item[building->count++];
    p->tile = tile;
    nextSetRect(&p->dest, l, t, right, bottom);
    p->x = r->left + l-x;
    p->y = r->top + t-y;
}

void scenePaint(const Scene *scene, unsigned char *pixels)
{
    int i, x, y;
    for(i = 0; i < scene->count; ++i) {
        const Placement *p = scene->item+i;
        const Rect *r = &p->dest;
        for(y = r->top; y < r->bottom; ++y) {
            const unsigned char *s = sheet[2*(p->y+y-r->top)] + p->x;
            for(x = r->left; x < r->right; ++x, ++s)
                if(*s & 3) pixels[y*SCREENW+x] = *s >> 6;
        }
    }
}

void sceneDiscard(void)
{
    building = NULL;
    pending = 1;
}

/* Pause text and the wipe back to the title modify the previous view. */
void sceneRestore(void)
{
    const Scene *s = pending ? building : visibleScene;
    int i;
    if(!s) return;
    scenePaint(s, baseAddr);
    for(i = 0; i < s->count; ++i) {
        Rect r = s->item[i].dest;
        rememberSprite(&r);
        addRectToUpdate(&r);
    }
    sceneDiscard();
}

int sceneCommit(void)
{
    if(!pending) return 0;
    visibleScene = building;
    pending = 0;
    return 1;
}
