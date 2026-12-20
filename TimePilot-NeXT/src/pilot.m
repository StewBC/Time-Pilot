//-----------------------------------------------------------------------------
// pilot.m
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

/* NeXTSTEP 3.3, monochrome. Only AppKit owns the event loop. */
#import <appkit/Application.h>
#import <appkit/Window.h>
#import <appkit/View.h>
#import <appkit/graphics.h>
#import <dpsclient/dpsNeXT.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include "globals.h"
#include "audio.h"
#include "game.h"
#include "input.h"

#ifdef CACHE_2X
#include "bands.h"
#define SCALE 2
#import <appkit/NXBitmapImageRep.h>
#import <appkit/NXImage.h>
#import <dpsclient/psops.h>
#import <dpsclient/wraps.h>
#include "scene.h"
static id atlas;
static int atlasState;
static id opaqueAtlas;
static int opaqueState;
static id cacheWindow;
static NXRect eraseList[MAX_OBJECTS];
static int eraseCount;

static int updateBits(void)
{
    int changed = bandsUpdate();
    return sceneCommit() || changed;
}

static int buildAtlas(void)
{
    NXSize size;
    id rep;
    if(!sceneInit()) return 0;
    size.width = 2*SHEET_W;
    size.height = 2*SHEET_H;
    rep = [[NXBitmapImageRep alloc] initData:&sheet[0][0]
        pixelsWide:2*SHEET_W pixelsHigh:2*SHEET_H bitsPerSample:2
        samplesPerPixel:2 hasAlpha:YES isPlanar:NO colorSpace:NX_OneIsWhiteColorSpace
        bytesPerRow:SHEET_W bitsPerPixel:4];
    [rep setSize:&size];
    atlas = [[NXImage alloc] initSize:&size];
    [atlas setScalable:NO];
    [atlas setUnique:YES];
    [atlas setDataRetained:YES];
    [atlas setCacheDepthBounded:NO];
    return rep && atlas && [atlas useRepresentation:rep];
}

static void drawScene(void)
{
    int i;
    eraseCount = visibleScene ? visibleScene->count : 0;
    for(i = 0; i < eraseCount; ++i) {
        const Rect *r = &visibleScene->item[i].dest;
        NXSetRect(&eraseList[i], 2*r->left, 2*(SCREENH-r->bottom),
                  2*(r->right-r->left), 2*(r->bottom-r->top));
    }
    for(i = 0; i < eraseCount; ++i) {
        const Placement *p = visibleScene->item+i;
        const Rect *r = &p->dest;
        int w = 2*(r->right-r->left), h = 2*(r->bottom-r->top);
        int j;
        if(p->tile == SHOT_WHITE || p->tile == SHOT_GRAY) {
            /* Preserve layer order by grouping only consecutive shots. */
            j = i+1;
            while(j < eraseCount && visibleScene->item[j].tile == p->tile) ++j;
            PSsetgray(p->tile == SHOT_WHITE ? NX_WHITE : NX_LTGRAY);
            NXRectFillList(eraseList+i, j-i);
            i = j-1;
            continue;
        }
        /* The game clears to black. A sprite can copy its black margins
         * only when it cannot cover any earlier placement in this draw. */
        for(j = 0; j < i; ++j) {
            const Rect *b = &visibleScene->item[j].dest;
            if(b->right > r->left && b->left < r->right &&
               b->bottom > r->top && b->top < r->bottom) break;
        }
        PScomposite(2*p->x, 2*(SHEET_H-p->y)-h, w, h, j==i ? opaqueState : atlasState,
                    eraseList[i].origin.x, eraseList[i].origin.y, j==i ? NX_COPY : NX_SOVER);
    }
}
#else
#define SCALE 1
#define updateBits nextUpdate
#endif

static id view;
static NXRect area;
static DPSTimedEntry timer;
static FILE *timing;
static double anchor;
static long ticks;

static void finish(void)
{
    audioCleanup();
    if(timing) fclose(timing);
}

static double seconds(void)
{
    struct timeval t;
    gettimeofday(&t, NULL);
    return t.tv_sec + 0.000001 * t.tv_usec;
}

#ifdef CACHE_2X
static void drawBand(const DisplayBand *band, int full)
{
    int top = full ? 0 : band->top;
    int bottom = full ? SCREENH : band->bottom;
    int height = 2*(bottom-top);
    NXRect dest;
    const unsigned char *planes[5];
    if(height <= 0) return;
    planes[0] = (const unsigned char *)band->pixels + top*band->width;
    planes[1] = planes[2] = planes[3] = planes[4] = NULL;
    NXSetRect(&dest, 2*band->left, 2*(SCREENH-bottom), 2*band->width, height);
    NXDrawBitmap(&dest, 2*band->width, height, 2, 1, 2, band->width/2,
                 NO, NO, NX_OneIsWhiteColorSpace, planes);
}

static void drawBits(int full)
{
    if(!full && eraseCount) {
        PSsetgray(NX_BLACK);
        NXRectFillList(eraseList, eraseCount);
    }
    drawBand(&playBand, full);
    drawBand(&scoreBand, full);
    drawScene();
}
#else
static void drawBits(int full)
{
    const unsigned char *planes[5];
    planes[0] = packedFrame;
    planes[1] = planes[2] = planes[3] = planes[4] = NULL;
    NXDrawBitmap(&area, SCREENW, SCREENH, 2, 1, 2, SCREENW / 4,
                 NO, NO, NX_OneIsWhiteColorSpace, planes);
}

#endif

/* Map the NeXT Symbol arrows to the original Mac key codes. */
static unsigned char gameKey(NXEvent *event)
{
    unsigned int code = event->data.key.charCode;
    if(event->data.key.charSet == NX_SYMBOLSET) {
        switch(code) {
        case 172: return 28;
        case 173: return 30;
        case 174: return 29;
        case 175: return 31;
        }
        return 0;
    }
    if(code >= 'A' && code <= 'Z') code += 32;
    return code < 128 ? code : 0;
}

@interface PilotView : View
- drawSelf:(const NXRect *)rects :(int)count;
- (BOOL)acceptsFirstResponder;
- keyDown:(NXEvent *)event;
- keyUp:(NXEvent *)event;
- windowDidResignKey:sender;
- windowWillClose:sender;
@end

@implementation PilotView
- drawSelf:(const NXRect *)rects :(int)count
{
    drawBits(1);
    return self;
}

- (BOOL)acceptsFirstResponder
{
    return YES;
}

- keyDown:(NXEvent *)event
{
    unsigned char key = gameKey(event);
    if(key && !event->data.key.repeat) inputKeyDown(key);
    return self;
}

- keyUp:(NXEvent *)event
{
    unsigned char key = gameKey(event);
    if(key) inputKeyUp(key);
    return self;
}

- windowDidResignKey:sender
{
    inputReset();
    return self;
}

- windowWillClose:sender
{
    DPSRemoveTimedEntry(timer);
    [NXApp stop:nil];
    return self;
}
@end

/* Count only uninterrupted play after READY. Times include DPS completion.
 * Sample the death interval independently of the 300-frame reports. */
static void measure(double now, int advanced)
{
    static int frames, steps, over50, peak;
    static double start, last, death;
    if(!timing) return;
    if(!advanced) {
        last = death = 0;
        return;
    }
    if(death && (gamePhase != PLAY || !playerExitTimer)) {
        if(gamePhase == GAME_OVER || (gamePhase == PLAY && prePlayTimer))
            fprintf(timing, "death wait %.3f s, lives %d\n", now - death, playerLives);
        death = 0;
    }
    if(gamePhase != PLAY || prePlayTimer) {
        last = 0;
        return;
    }
    /* After a pause or a long interruption, omit partial death waits. */
    if(!death && (exitGameMask & EXIT_PLAYER_DIED) && playerExitTimer <= advanced)
        death = now;
    if(!last) {
        frames = steps = over50 = peak = 0;
        start = last = now;
        return;
    }
    if(now - last > 0.050) over50++;
    if(numberOfEnemies > peak) peak = numberOfEnemies;
    steps += advanced;
    last = now;
    if(++frames == 300 || (frames >= 30 && playerExitTimer >= PLAYER_DIED_TIMER - 2)) {
        fprintf(timing, "%s stage %d frames %d seconds %.3f fps %.2f ticks %d Hz %.2f over50 %d peakEnemies %d\n",
                demoAttractMode ? "demo" : "play", activeStage + 1, frames, now - start,
                frames / (now - start), steps, steps / (now - start), over50, peak);
        last = 0;
    }
}

static void tick(DPSTimedEntry entry, double time, void *data)
{
    double now, delay;
    int due, i;
    DPSRemoveTimedEntry(entry);
    now = seconds();
    due = (long)((now - anchor) * 60 + 0.5) - ticks;
    /* A clock jump or a long suspension must not trap the event loop. */
    if(due > 15 || due < 0) {
        measure(now, 0);
        anchor = now;
        ticks = 0;
        due = 0;
    }
    for(i = 0; i < due; i++) {
        if(!gameTick(i == due - 1)) {
            /* stop: inside a timed entry can wait for another key event. */
            finish();
            exit(0);
        }
    }
    ticks += due;
    if(updateBits()) {
        [view lockFocus];
        drawBits(0);
        [view unlockFocus];
#ifdef CACHE_2X
        [cacheWindow flushWindow];
#endif
        DPSFlushContext(DPSGetCurrentContext());
        DPSWaitContext(DPSGetCurrentContext());
        measure(seconds(), due);
    }
    /* Keep deadlines on the original 30 Hz grid even after a late draw. */
    delay = (ticks / 2 + 1) / 30.0 - (seconds() - anchor);
    if(delay < 0.001) delay = 0.001;
    timer = DPSAddTimedEntry(delay, tick, NULL, NX_BASETHRESHOLD);
}

int main(int argc, char **argv)
{
    NXRect content;
    id window, app = [Application new];
    int backing = NX_NONRETAINED;
    if(!app) return 1;
#ifdef CACHE_2X
    bandsInit();
    NXSetRect(&content, 112, 268, 2*SCREENW, 2*SCREENH);
#else
    NXSetRect(&content, 176, 296, SCREENW, SCREENH);
#endif
    NXSetRect(&area, 0, 0, SCALE*SCREENW, SCALE*SCREENH);
#ifdef CACHE_2X
    /* Erase and composite into the backing store, then flush once. */
    backing = NX_BUFFERED;
#endif
    window = [[Window alloc] initContent:&content style:NX_TITLEDSTYLE
                    backing:backing buttonMask:NX_CLOSEBUTTONMASK defer:NO];
    view = [[PilotView alloc] initFrame:&area];
    if(!window || !view) return 1;
    [view setClipping:NO];
    [view setOpaque:YES];
    [view setAutodisplay:NO];
    [window setContentView:view];
    [window setDelegate:view];
#ifdef CACHE_2X
    cacheWindow = window;
    if([window backingType] != NX_BUFFERED) return 1;
    if(!buildAtlas()) return 1;
#endif
    [window setTitle:"Time Pilot"];
    [window setBackgroundGray:NX_BLACK];
#ifdef CACHE_2X
    timing = fopen("/tmp/timepilot-cache.log", "w");
#else
    timing = fopen("/tmp/timepilot.log", "w");
#endif
    if(timing) setlinebuf(timing);
    audioInit(timing);
    gameStart();
    updateBits();
    [app activateSelf:YES];
    [window makeKeyAndOrderFront:nil];
    [window display];
    [window makeFirstResponder:view];
#ifdef CACHE_2X
    /* Cache the sheet and its source coordinate system once, before
     * starting the clock. Keep its unique window alive in atlas. */
    if(![atlas lockFocus]) return 1;
    PSgstate();
    atlasState = DPSDefineUserObject(0);
    [atlas unlockFocus];
    {
        NXRect bounds;
        NXSetRect(&bounds, 0, 0, SHEET_W*2, SHEET_H*2);
        opaqueAtlas = [[NXImage alloc] initSize:&bounds.size];
        [opaqueAtlas setUnique:YES];
        if(![opaqueAtlas useCacheWithDepth:NX_TwoBitGrayDepth] ||
           ![opaqueAtlas lockFocus]) return 1;
        PSsetgray(NX_BLACK);
        NXRectFill(&bounds);
        PScomposite(0, 0, bounds.size.width, bounds.size.height, atlasState, 0, 0, NX_SOVER);
        PSgstate();
        opaqueState = DPSDefineUserObject(0);
        [opaqueAtlas unlockFocus];
    }
    DPSWaitContext(DPSGetCurrentContext());
#endif
    anchor = seconds();
    timer = DPSAddTimedEntry(1.0 / 30, tick, NULL, NX_BASETHRESHOLD);
    [app run];
    finish();
    return 0;
}
