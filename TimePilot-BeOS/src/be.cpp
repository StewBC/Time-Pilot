//-----------------------------------------------------------------------------
// be.cpp
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

#include <Application.h>
#include <Bitmap.h>
#include <OS.h>
#include <Screen.h>
#include <View.h>
#include <Window.h>
#include <game/WindowScreen.h>
#include <media/SoundPlayer.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" {
#include "beos.h"
#include "audio.h"
#include "audio_data.h"
#include "globals.h"
#include "input.h"
#include "resids.h"
#include "ui.h"
#include "update.h"

    extern const int32_t playerJoyAngles[16];
}

static const uint8 beColorLut[TP_NUM_COLORS] = {
    0, 255, 21, 233, 156, 96, 169, 118, 85, 208,
    16, 69, 116, 32, 5, 9, 41, 42, 13, 0
};

static unsigned char *beBuffer;
static uint32 bePalette[256];
static uint32 bePages[2][SCREENW * SCREENH];
static volatile int32 beReadPage;
static int32 beWritePage;
static BBitmap *beBitmap;
static BWindow *beWindow;
static BView *beView;
static thread_id beThread = -1;
static sem_id beReady = -1;
static bigtime_t beNext;
static volatile uint32 beHeld;
static volatile unsigned char beChar;
static volatile int beCharReady;
static int beClosing;
static int beOk;

/* F11 flips this. The game thread notices between frames and asks the
   app thread to connect or disconnect. 0 is the window, 1 is full screen. */
enum {
    BE_MODE_WINDOW = 0,
    BE_MODE_FULL = 1,
    BE_SWITCH = 'Bfsw'
};

static BWindowScreen *beScreen;
static volatile int32 beMode;
static volatile int32 beWant;
static volatile int32 beSwitchSeq;
static volatile int32 beSwitchDone;
static volatile int beDropping;
static volatile int bePaintAll;
static int beRegMode = -1;
static uint8 *volatile beFrame;
static int32 beFrameStride;
static int32 beFrameW;
static int32 beFrameH;
static bigtime_t beF11Block;
static rgb_color beColors[256];
/* Last frame's damage. The playfield clear is not in the update list,
   so the card still shows those pixels until we copy them again. */
static Rect bePrevRects[30];
static uint32 bePrevCount;
static int beThisPlayfield;
static int beLastPlayfield;
static int beForcePlayfield;
static uint32 bePlaySky;

static uint32 mode13(unsigned char pixel) {
    uint32 red;
    uint32 green;
    uint32 blue;

    red = ((pixel >> 4) & 1) << 3;
    green = ((pixel >> 6) & 1) << 3;
    blue = ((pixel >> 7) & 1) << 3;
    red |= ((pixel >> 2) & 1) << 2;
    green |= ((pixel >> 5) & 1) << 2;
    blue |= ((pixel >> 3) & 1) << 2;
    red |= ((pixel >> 1) & 1) << 1;
    green |= ((pixel >> 1) & 1) << 1;
    blue |= ((pixel >> 1) & 1) << 1;
    red |= pixel & 1;
    green |= pixel & 1;
    blue |= pixel & 1;
    return (blue * 0x11 << 24) | (green * 0x11 << 16) | (red * 0x11 << 8);
}

static void beBuildPalette(void) {
    int i;

    /* palette.txt names the art colors. The buffer holds Mode 13 indices,
       so the hardware palette is that same map. */
    for(i = 0; i < 256; i++) {
        uint32 packed;

        packed = mode13((unsigned char)i);
        bePalette[i] = packed;
        beColors[i].red = (packed >> 8) & 0xff;
        beColors[i].green = (packed >> 16) & 0xff;
        beColors[i].blue = (packed >> 24) & 0xff;
        beColors[i].alpha = 255;
    }
}

static unsigned char beByte(const char *bytes, int32 numBytes) {
    if(numBytes < 1) {
        return 0;
    }
    return (unsigned char)bytes[0];
}

static uint32 beBit(unsigned char key) {
    switch(key) {
        case B_UP_ARROW:
        case 'w':
        case 'W':
            return INPUT_UP;
        case B_DOWN_ARROW:
        case 's':
        case 'S':
            return INPUT_DOWN;
        case B_LEFT_ARROW:
        case 'a':
        case 'A':
            return INPUT_LEFT;
        case B_RIGHT_ARROW:
        case 'd':
        case 'D':
            return INPUT_RIGHT;
        case '[':
            return INPUT_ROTATE_LEFT;
        case ']':
            return INPUT_ROTATE_RIGHT;
        case ' ':
        case '1':
            return INPUT_FIRE;
        case '2':
            return INPUT_2P;
        case 'p':
        case 'P':
            return INPUT_PAUSE;
        case B_ESCAPE:
            return INPUT_QUIT;
        default:
            return 0;
    }
}

static unsigned char beLetter(unsigned char key) {
    if(key >= 'a' && key <= 'z') {
        return key;
    }
    if(key >= 'A' && key <= 'Z') {
        return (unsigned char)(key - 'A' + 'a');
    }
    if(key == '.') {
        return key;
    }
    return 0;
}

static void beNoteKey(unsigned char key, int down) {
    unsigned char letter;
    uint32 bit;

    bit = beBit(key);
    if(down) {
        if(bit == 0 || (beHeld & bit) == 0) {
            letter = beLetter(key);
            if(letter != 0) {
                beChar = letter;
                beCharReady = 1;
            }
        }
        if(bit != 0) {
            beHeld |= bit;
        }
    } else if(bit != 0) {
        beHeld &= ~bit;
    }
}

class BeView : public BView {
public:
    BeView(BRect frame);
    virtual	void		Draw(BRect update);
    virtual	void		KeyDown(const char *bytes, int32 numBytes);
    virtual	void		KeyUp(const char *bytes, int32 numBytes);
};

class BeWindow : public BWindow {
public:
    BeWindow(BRect frame);
    virtual	void		DispatchMessage(BMessage *msg, BHandler *target);
    virtual	bool		QuitRequested(void);
};

class BeScreen : public BWindowScreen {
public:
    BeScreen(status_t *error);
    virtual	void		DispatchMessage(BMessage *msg, BHandler *target);
    virtual	void		ScreenConnected(bool active);
    virtual	bool		QuitRequested(void);
};

class BeApp : public BApplication {
public:
    BeApp(void);
    virtual	void		ReadyToRun(void);
    virtual	void		MessageReceived(BMessage *msg);
};

BeView::BeView(BRect frame)
    : BView(frame, "game", B_FOLLOW_ALL, B_WILL_DRAW | B_NAVIGABLE) {
    beView = this;
    /* An opaque view colour is filled in before Draw(). That fill was the
       black frame between pictures. */
    SetViewColor(B_TRANSPARENT_COLOR);
}

void BeView::Draw(BRect) {
    uint32 *dest;
    const uint32 *src;
    int32 y;
    int32 stride;
    BScreen screen(Window());

    if(beBitmap == NULL || beMode == BE_MODE_FULL) {
        return;
    }
    src = bePages[beReadPage];
    stride = beBitmap->BytesPerRow() / 4;
    dest = (uint32 *)beBitmap->Bits();
    for(y = 0; y < SCREENH; y++) {
        memcpy(dest + y * stride, src + y * SCREENW, SCREENW * sizeof(uint32));
    }
    /* The bitmap is complete. Wait for the retrace, then show it. */
    screen.WaitForRetrace();
    DrawBitmap(beBitmap, BRect(0, 0, 639, 479));
}

void BeView::KeyDown(const char *bytes, int32 numBytes) {
    beNoteKey(beByte(bytes, numBytes), 1);
}

void BeView::KeyUp(const char *bytes, int32 numBytes) {
    beNoteKey(beByte(bytes, numBytes), 0);
}

BeWindow::BeWindow(BRect frame)
    : BWindow(frame, "Time Pilot", B_TITLED_WINDOW, 0) {
    AddChild(new BeView(Bounds()));
    if(beView != NULL) {
        beView->MakeFocus(true);
    }
}

static int beModeKey(BMessage *msg) {
    int32 raw;
    bigtime_t now;

    if(msg == NULL) {
        return 0;
    }
    if(msg->what != B_KEY_DOWN && msg->what != B_UNMAPPED_KEY_DOWN) {
        return 0;
    }
    raw = 0;
    if(msg->FindInt32("key", &raw) != B_OK || raw != B_F11_KEY) {
        return 0;
    }
    /* Eat repeats while a switch is pending, and for a moment after one. */
    now = system_time();
    if(beWant != beMode || now < beF11Block) {
        return 1;
    }
    beF11Block = now + 500000;
    beWant ^= 1;
    return 1;
}

/* The full-screen window has no view, so 1 and 2 never reached KeyDown. */
static int beKeyMessage(BMessage *msg) {
    const char *bytes;
    const void *data;
    ssize_t size;
    int32 raw;
    int down;
    unsigned char key;

    if(msg == NULL) {
        return 0;
    }
    if(msg->what == B_KEY_DOWN || msg->what == B_UNMAPPED_KEY_DOWN) {
        down = 1;
    } else if(msg->what == B_KEY_UP || msg->what == B_UNMAPPED_KEY_UP) {
        down = 0;
    } else {
        return 0;
    }
    bytes = NULL;
    if(msg->FindString("bytes", &bytes) != B_OK || bytes == NULL) {
        data = NULL;
        size = 0;
        if(msg->FindData("bytes", B_STRING_TYPE, &data, &size) == B_OK &&
                data != NULL && size > 0) {
            bytes = (const char *)data;
        } else {
            bytes = "";
        }
    }
    raw = 0;
    msg->FindInt32("key", &raw);
    key = (unsigned char)bytes[0];
    if(key == 0 && (raw == B_ESCAPE || raw == B_LEFT_ARROW ||
                    raw == B_RIGHT_ARROW || raw == B_UP_ARROW || raw == B_DOWN_ARROW)) {
        key = (unsigned char)raw;
    }
    beNoteKey(key, down);
    return 1;
}

void BeWindow::DispatchMessage(BMessage *msg, BHandler *target) {
    if(beModeKey(msg)) {
        return;
    }
    BWindow::DispatchMessage(msg, target);
}

bool BeWindow::QuitRequested(void) {
    beClosing = 1;
    global_quit = 1;
    exitGameMask |= EXIT_USER_QUIT;
    beHeld |= INPUT_QUIT;
    return true;
}

BeScreen::BeScreen(status_t *error)
    : BWindowScreen("Time Pilot", B_8_BIT_640x480, error, false) {
}

void BeScreen::DispatchMessage(BMessage *msg, BHandler *target) {
    if(beModeKey(msg) || beKeyMessage(msg)) {
        return;
    }
    BWindowScreen::DispatchMessage(msg, target);
}

void BeScreen::ScreenConnected(bool active) {
    graphics_card_info *info;

    BWindowScreen::ScreenConnected(active);
    if(!active) {
        beFrame = NULL;
        beRegMode = -1;
        if(!beDropping) {
            beMode = BE_MODE_WINDOW;
            beWant = BE_MODE_WINDOW;
        }
        return;
    }
    info = CardInfo();
    if(info == NULL || info->frame_buffer == NULL) {
        fprintf(stderr, "Time Pilot: full screen has no frame buffer\n");
        beFrame = NULL;
        return;
    }
    fprintf(stderr, "Time Pilot: card %d x %d x %d stride %d\n",
            (int)info->width, (int)info->height,
            (int)info->bits_per_pixel, (int)info->bytes_per_row);
    if(info->bits_per_pixel != 8 || info->width < 640 || info->height < 480 ||
            info->bytes_per_row < 640) {
        beFrame = NULL;
        return;
    }
    beFrameStride = info->bytes_per_row;
    beFrameW = info->width;
    beFrameH = info->height;
    SetColorList(beColors, 0, 255);
    bePaintAll = 1;
    beFrame = (uint8 *)info->frame_buffer;
}

bool BeScreen::QuitRequested(void) {
    if(!IsHidden()) {
        beDropping = 1;
        Disconnect();
        beDropping = 0;
    }
    beFrame = NULL;
    beMode = BE_MODE_WINDOW;
    beWant = BE_MODE_WINDOW;
    beClosing = 1;
    global_quit = 1;
    exitGameMask |= EXIT_USER_QUIT;
    beHeld |= INPUT_QUIT;
    return true;
}

BeApp::BeApp(void)
    : BApplication("application/x-vnd.swessels.timepilot") {
}

void BeApp::ReadyToRun(void) {
    float bw;
    float bh;

    beBuildPalette();
    beBitmap = new BBitmap(BRect(0, 0, SCREENW - 1, SCREENH - 1), B_RGB32);
    beWindow = new BeWindow(BRect(40, 40, 40 + 639, 40 + 479));
    beWindow->Show();
    if(beWindow->Lock()) {
        bw = beWindow->Frame().Width() - beWindow->Bounds().Width();
        bh = beWindow->Frame().Height() - beWindow->Bounds().Height();
        beWindow->ResizeTo(639 + bw, 479 + bh);
        beWindow->Activate(true);
        beWindow->Unlock();
    }
    beOk = beBitmap != NULL && beBitmap->IsValid();
    {
        status_t screenErr;

        screenErr = B_OK;
        beScreen = new BeScreen(&screenErr);
        if(beScreen == NULL || screenErr != B_OK) {
            fprintf(stderr, "Time Pilot: full screen unavailable (%ld)\n",
                    screenErr);
            delete beScreen;
            beScreen = NULL;
        }
    }
    release_sem(beReady);
}

static int32 beRun(void *) {
    BeApp *app;

    app = new BeApp();
    app->Run();
    return 0;
}

static void beLeaveFull(void) {
    beDropping = 1;
    if(beScreen != NULL && !beScreen->IsHidden()) {
        beScreen->Disconnect();
        beScreen->Hide();
    }
    beDropping = 0;
    beFrame = NULL;
    beRegMode = -1;
    beMode = BE_MODE_WINDOW;
    if(beWindow != NULL && beWindow->Lock()) {
        beWindow->Activate(true);
        beWindow->Unlock();
    }
}

static void beDoSwitch(int32 seq) {
    int32 want;
    bigtime_t block;

    want = beWant;
    if(want == BE_MODE_FULL && beScreen != NULL) {
        if(beScreen->IsHidden()) {
            beScreen->Show();
        }
        if(beFrame == NULL) {
            bigtime_t start;

            start = system_time();
            while(beFrame == NULL && system_time() - start < 300000) {
                snooze(2000);
            }
        }
        if(beFrame == NULL) {
            beScreen->SetSpace(B_8_BIT_640x480);
        }
        if(beFrame == NULL) {
            fprintf(stderr, "Time Pilot: full screen failed\n");
            beLeaveFull();
            beWant = BE_MODE_WINDOW;
        } else {
            beMode = BE_MODE_FULL;
            fprintf(stderr, "Time Pilot: full screen\n");
        }
    } else {
        beLeaveFull();
        beWant = BE_MODE_WINDOW;
        if(want == BE_MODE_FULL) {
            fprintf(stderr, "Time Pilot: full screen unavailable\n");
        } else {
            fprintf(stderr, "Time Pilot: window\n");
        }
    }
    block = system_time() + 300000;
    if(block > beF11Block) {
        beF11Block = block;
    }
    beSwitchDone = seq;
}

void BeApp::MessageReceived(BMessage *msg) {
    int32 seq;

    if(msg->what == BE_SWITCH) {
        seq = 0;
        msg->FindInt32("seq", &seq);
        beDoSwitch(seq);
        return;
    }
    BApplication::MessageReceived(msg);
}

static void beApplyRequest(void) {
    int32 want;
    int32 seq;
    bigtime_t start;
    BMessage msg(BE_SWITCH);

    if(beClosing) {
        return;
    }
    want = beWant;
    if(want == beMode) {
        return;
    }
    seq = beSwitchSeq + 1;
    beSwitchSeq = seq;
    msg.AddInt32("seq", seq);
    if(be_app == NULL || be_app->PostMessage(&msg) != B_OK) {
        beWant = beMode;
        return;
    }
    start = system_time();
    while(beSwitchDone != seq) {
        if(system_time() - start > 2000000) {
            fprintf(stderr, "Time Pilot: screen switch timed out\n");
            beWant = beMode;
            return;
        }
        snooze(2000);
    }
}

static void beExpandRect(int32 left, int32 top, int32 right, int32 bottom) {
    uint8 *frame;
    int32 stride;
    int32 y;

    frame = beFrame;
    stride = beFrameStride;
    if(frame == NULL || baseAddr == NULL || stride < 640) {
        return;
    }
    if(left < 0) {
        left = 0;
    }
    if(top < 0) {
        top = 0;
    }
    if(right > SCREENW) {
        right = SCREENW;
    }
    if(bottom > SCREENH) {
        bottom = SCREENH;
    }
    if(beFrameW / 2 < right) {
        right = beFrameW / 2;
    }
    if(beFrameH / 2 < bottom) {
        bottom = beFrameH / 2;
    }
    if(left >= right || top >= bottom) {
        return;
    }
    for(y = top; y < bottom; y++) {
        unsigned char *src;
        uint8 *d0;
        uint8 *d1;
        int32 x;
        int32 n;

        if(beFrame == NULL) {
            return;
        }
        src = baseAddr + y * rowBytes + left;
        d0 = frame + (y * 2) * stride + left * 2;
        d1 = d0 + stride;
        n = right - left;
        if((left & 1) == 0 && (stride & 1) == 0) {
            for(x = 0; x < n; x++) {
                uint8 p;
                uint16 pair;

                p = src[x];
                pair = (uint16)p | ((uint16)p << 8);
                ((uint16 *)d0)[x] = pair;
                ((uint16 *)d1)[x] = pair;
            }
        } else {
            for(x = 0; x < n; x++) {
                uint8 p;

                p = src[x];
                d0[x * 2] = p;
                d0[x * 2 + 1] = p;
                d1[x * 2] = p;
                d1[x * 2 + 1] = p;
            }
        }
    }
}

static int beInsidePlayfield(const Rect *rect) {
    return rect->left >= 0 && rect->top >= 0 &&
           rect->right <= SCREEN_PLAYAREA_RIGHT &&
           rect->bottom <= SCREEN_PLAYAREA_BOTTOM;
}

static void beFinishDamage(void) {
    uint32 n;
    uint32 i;

    n = getUpdateRectCount();
    if(n > 30) {
        n = 30;
    }
    for(i = 0; i < n; i++) {
        getUpdateRect(i, &bePrevRects[i]);
    }
    bePrevCount = n;
    beLastPlayfield = beThisPlayfield;
    beThisPlayfield = 0;
}

static void beBlitFull(void) {
    uint32 n;
    uint32 i;
    int covered;

    if(beScreen != NULL && beRegMode != BE_MODE_FULL) {
        beScreen->RegisterThread(find_thread(NULL));
        beRegMode = BE_MODE_FULL;
    }
    if(beFrame == NULL) {
        return;
    }
    /* covered 1: the whole card matches the buffer.
       covered 2: the playfield matches; the score panel may not. */
    covered = 0;
    if(bePaintAll) {
        beExpandRect(0, 0, SCREENW, SCREENH);
        bePaintAll = 0;
        beForcePlayfield = 0;
        covered = 1;
    } else if(beForcePlayfield) {
        beExpandRect(0, 0, SCREEN_PLAYAREA_RIGHT, SCREEN_PLAYAREA_BOTTOM);
        beForcePlayfield = 0;
        covered = 2;
    } else if(beThisPlayfield) {
        for(i = 0; i < bePrevCount; i++) {
            beExpandRect(bePrevRects[i].left, bePrevRects[i].top,
                         bePrevRects[i].right, bePrevRects[i].bottom);
        }
    }
    if(covered == 1) {
        return;
    }
    n = getUpdateRectCount();
    for(i = 0; i < n; i++) {
        Rect rect;

        getUpdateRect(i, &rect);
        if(covered == 2 && beInsidePlayfield(&rect)) {
            continue;
        }
        beExpandRect(rect.left, rect.top, rect.right, rect.bottom);
    }
}

static void beBlit(void) {
    uint32 *dest;
    unsigned char *src;
    int32 x;
    int32 y;

    if(beClosing || baseAddr == NULL) {
        return;
    }
    beApplyRequest();
    if(beMode == BE_MODE_FULL) {
        beBlitFull();
        beFinishDamage();
        return;
    }
    dest = bePages[beWritePage];
    src = baseAddr;
    for(y = 0; y < SCREENH; y++) {
        for(x = 0; x < SCREENW; x++) {
            dest[x] = bePalette[src[x]];
        }
        src += rowBytes;
        dest += SCREENW;
    }
    beReadPage = beWritePage;
    beWritePage ^= 1;
    beFinishDamage();
    if(beWindow == NULL || beView == NULL) {
        return;
    }
    if(beWindow->LockWithTimeout(0) != B_OK) {
        return;
    }
    beView->Invalidate();
    beWindow->Unlock();
}

static void beFill(int32 X, int32 Y, int32 W, int32 H, uint32_t color, int mark) {
    int32 xEnd;
    int32 yEnd;
    int32 row;
    unsigned char mapped;
    Rect fillRect;

    if(baseAddr == NULL || W <= 0 || H <= 0) {
        return;
    }
    if(X < 0) {
        W += X;
        X = 0;
    }
    if(Y < 0) {
        H += Y;
        Y = 0;
    }
    xEnd = X + W;
    yEnd = Y + H;
    if(xEnd > SCREENW) {
        xEnd = SCREENW;
    }
    if(yEnd > SCREENH) {
        yEnd = SCREENH;
    }
    if(X >= xEnd || Y >= yEnd) {
        return;
    }

    mapped = beosMapColor(color);
    for(row = Y; row < yEnd; row++) {
        memset(baseAddr + row * rowBytes + X, mapped, (size_t)(xEnd - X));
    }
    if(!mark) {
        return;
    }
    fillRect.left = X;
    fillRect.top = Y;
    fillRect.right = xEnd;
    fillRect.bottom = yEnd;
    addRectToUpdate(&fillRect);
}

/* Four channels, numbered the way the Archie cue table numbers them.
   Channel 1 is the boss tune or the rocket loop. The boss owns it.
   Channels 2 and 3 are effects. A louder explosion replaces a quieter
   effect, and the same explosion restarts in place. Channel 4 is the
   player shot, quieter, and nothing else uses it.
   The game thread only marks a channel started or stopped. The
   BSoundPlayer hook, on the media server thread, resamples. A looping
   cue walks a phase pointer. There is no 0.2 second VIDC restart. */

#define AUDIO_NONE                 (-1)
#define AUDIO_MAX_CHANNELS         4
#define AUDIO_SOURCE_COUNT         (AUDIO_WAVE_START + 1)
#define AUDIO_AMP_LOUD             0x017FU
#define AUDIO_AMP_MEDIUM           0x0168U
#define AUDIO_AMP_TUNE             0x017FU
#define AUDIO_CHUNK                128
/* &17F is the loud cue and &130 is the player shot. Map that span so one
   loud voice stays near a third of full scale. */
#define AUDIO_GAIN_LOUD            128

struct AudioCue {
    uint16 amplitude;
    uint8 preferred;
    uint8 loops;
    uint8 forcePreferred;
    uint8 singleInstance;
};

struct AudioChan {
    volatile int32 source;
    volatile int32 gen;
    volatile int32 done;
    uint8 loops;
    int32 seen;
    int32 current;
    uint32 phase;
    uint32 step;
    float rate;
};

static const AudioCue audioCues[AUDIO_SOURCE_COUNT] = {
    {AUDIO_AMP_LOUD,   2, 0, 0, 0},
    {AUDIO_AMP_MEDIUM, 2, 0, 0, 0},
    {AUDIO_AMP_TUNE,   1, 1, 1, 1},
    {AUDIO_AMP_TUNE,   1, 1, 1, 1},
    {AUDIO_AMP_TUNE,   1, 1, 1, 1},
    {AUDIO_AMP_TUNE,   1, 1, 1, 1},
    {AUDIO_AMP_MEDIUM, 2, 0, 0, 0},
    {AUDIO_AMP_LOUD,   3, 0, 0, 0},
    {AUDIO_AMP_MEDIUM, 3, 0, 0, 0},
    {AUDIO_AMP_LOUD,   3, 0, 0, 0},
    {AUDIO_AMP_TUNE,   1, 0, 1, 1},
    {AUDIO_AMP_TUNE,   1, 0, 1, 1},
    {AUDIO_AMP_TUNE,   2, 0, 1, 1},
    {AUDIO_AMP_LOUD,   2, 0, 0, 0},
    {0x0130U,          4, 0, 1, 1},
    {AUDIO_AMP_TUNE,   1, 1, 1, 1},
    {AUDIO_AMP_LOUD,   3, 0, 0, 0},
    {AUDIO_AMP_TUNE,   1, 0, 1, 1},
    {AUDIO_AMP_LOUD,   3, 0, 0, 0},
    {AUDIO_AMP_TUNE,   2, 0, 1, 1},
};

static AudioChan audioCh[AUDIO_MAX_CHANNELS];
static uint32 audioNextOneShot;
static uint32 audioRocketRetrigger;
static volatile int32 audioRun;
static BSoundPlayer *audioPlayer;

static int32 audioAtomic(volatile int32 *value, int32 add) {
    return atomic_add((int32 *)value, add);
}

static int32 audioGain(uint16 amplitude) {
    int32 span;

    if(amplitude <= 0x100) {
        return 0;
    }
    span = (int32)amplitude - 0x100;
    if(span > 0x7F) {
        span = 0x7F;
    }
    return span * AUDIO_GAIN_LOUD / 0x7F;
}

static uint32 audioPriority(int32 source) {
    if(source == AUDIO_BIG_EXPLOSION) {
        return 3;
    }
    if(source == AUDIO_ENEMY_EXPLODE || source == AUDIO_WAPON_EXPLODE ||
            source == AUDIO_EXTRA_LIFE) {
        return 2;
    }
    return 1;
}

static void audioResetChan(uint32 index) {
    audioCh[index].source = AUDIO_NONE;
    audioCh[index].loops = 0;
    audioCh[index].done = 0;
    audioCh[index].seen = 0;
    audioCh[index].current = AUDIO_NONE;
    audioCh[index].phase = 0;
    audioCh[index].step = 0;
    audioCh[index].rate = 0;
    audioCh[index].gen = 0;
}

static void audioStopChan(uint32 index) {
    audioCh[index].source = AUDIO_NONE;
    audioCh[index].loops = 0;
    audioAtomic(&audioCh[index].gen, 1);
}

static void audioBegin(int32 source, uint32 index) {
    audioCh[index].source = source;
    audioCh[index].loops = audioCues[source].loops;
    audioAtomic(&audioCh[index].gen, 1);
}

static uint32 audioFind(int32 source) {
    uint32 i;

    for(i = 0; i < AUDIO_MAX_CHANNELS; i++) {
        if(audioCh[i].source == source) {
            return i;
        }
    }
    return ~(uint32)0;
}

static void audioExpire(void) {
    uint32 i;

    for(i = 0; i < AUDIO_MAX_CHANNELS; i++) {
        int32 gen;

        if(audioCh[i].source == AUDIO_NONE || audioCh[i].loops) {
            continue;
        }
        gen = audioAtomic(&audioCh[i].gen, 0);
        if(audioCh[i].done == gen) {
            audioStopChan(i);
        }
    }
}

static void audioAdd(AudioChan *ch, int32 *acc, int32 frames, int32 channels, float outRate) {
    const tpaAudioSample *sample;
    const int8 *data;
    int32 source;
    int32 gen;
    int32 gain;
    int32 i;
    int loops;
    uint32 len;
    uint32 limit;

    gen = audioAtomic(&ch->gen, 0);
    if(gen != ch->seen) {
        ch->seen = gen;
        ch->phase = 0;
        ch->current = ch->source;
        ch->step = 0;
        ch->rate = 0;
    }
    source = ch->current;
    if(source < 0 || source >= AUDIO_SOURCE_COUNT) {
        return;
    }
    sample = &tpaAudioSamples[source];
    if(ch->rate != outRate) {
        ch->rate = outRate;
        ch->step = 0;
        if(sample->data != NULL && sample->length > 0 &&
                sample->length < 65536U && sample->rate > 0 && outRate >= 1.0f) {
            ch->step = (uint32)(((uint64)sample->rate << 16) / (uint32)outRate);
        }
    }
    if(ch->step == 0) {
        ch->current = AUDIO_NONE;
        if(!audioCues[source].loops) {
            ch->done = ch->seen;
            audioAtomic(&ch->gen, 0);
        }
        return;
    }

    data = sample->data;
    len = sample->length;
    limit = len << 16;
    loops = audioCues[source].loops;
    gain = audioGain(audioCues[source].amplitude);
    for(i = 0; i < frames; i++) {
        uint32 idx;
        uint32 frac;
        int32 s0;
        int32 s1;
        int32 value;
        int32 pos;

        if(ch->phase >= limit) {
            if(!loops) {
                ch->current = AUDIO_NONE;
                ch->done = ch->seen;
                audioAtomic(&ch->gen, 0);
                return;
            }
            while(ch->phase >= limit) {
                ch->phase -= limit;
            }
        }
        idx = ch->phase >> 16;
        frac = ch->phase & 0xffff;
        if(idx >= len) {
            idx = len - 1;
        }
        s0 = data[idx];
        if(idx + 1 < len) {
            s1 = data[idx + 1];
        } else if(loops) {
            s1 = data[0];
        } else {
            s1 = s0;
        }
        value = s0 + (((s1 - s0) * (int32)frac) >> 16);
        pos = i * channels;
        acc[pos] += value * gain;
        if(channels > 1) {
            acc[pos + 1] += value * gain;
        }
        ch->phase += ch->step;
    }
}

static void audioWrite(void *dest, const int32 *acc, int32 frames, int32 channels,
                       int isFloat, int swap) {
    int32 i;
    int32 n;

    n = frames * channels;
    if(isFloat) {
        float *out = (float *)dest;
        for(i = 0; i < n; i++) {
            int32 value = acc[i];
            if(value > 32767) {
                value = 32767;
            }
            if(value < -32767) {
                value = -32767;
            }
            out[i] = (float)value / 32768.0f;
        }
        return;
    }

    int16 *out = (int16 *)dest;
    for(i = 0; i < n; i++) {
        int32 value = acc[i];
        if(value > 32767) {
            value = 32767;
        }
        if(value < -32767) {
            value = -32767;
        }
        if(swap) {
            uint16 bits = (uint16)value;
            bits = (uint16)((bits << 8) | (bits >> 8));
            out[i] = (int16)bits;
        } else {
            out[i] = (int16)value;
        }
    }
}

static void audioMixChunk(void *dest, int32 frames, int32 channels, int isFloat,
                          int swap, float rate) {
    int32 acc[AUDIO_CHUNK * 2];
    int32 i;

    if(frames > AUDIO_CHUNK) {
        frames = AUDIO_CHUNK;
    }
    for(i = 0; i < frames * channels; i++) {
        acc[i] = 0;
    }
    for(i = 0; i < AUDIO_MAX_CHANNELS; i++) {
        audioAdd(&audioCh[i], acc, frames, channels, rate);
    }
    audioWrite(dest, acc, frames, channels, isFloat, swap);
}

static void audioHook(void *cookie, void *buffer, size_t size, const media_raw_audio_format &format) {
    static int logged;
    uint32 channels;
    size_t frames;
    size_t frameBytes;
    int isFloat;
    int swap;
    char *dest;

    UNUSED(cookie);
    if(audioAtomic(&audioRun, 0) == 0 || buffer == NULL || size == 0) {
        if(buffer != NULL && size > 0) {
            memset(buffer, 0, size);
        }
        return;
    }
    if(!logged) {
        logged = 1;
        fprintf(stderr, "Time Pilot: audio hook %.0f Hz %lu ch fmt %#lx order %lu\n",
                format.frame_rate, format.channel_count, format.format, format.byte_order);
    }
    channels = format.channel_count;
    isFloat = format.format == media_raw_audio_format::B_AUDIO_FLOAT;
    swap = 0;
    if(format.format == media_raw_audio_format::B_AUDIO_SHORT) {
        frameBytes = sizeof(int16) * channels;
        if(format.byte_order == B_MEDIA_LITTLE_ENDIAN) {
            swap = 1;
        }
    } else if(isFloat) {
        frameBytes = sizeof(float) * channels;
    } else {
        memset(buffer, 0, size);
        return;
    }
    if(channels < 1 || channels > 2 || format.frame_rate < 1.0f || frameBytes == 0) {
        memset(buffer, 0, size);
        return;
    }
    frames = size / frameBytes;
    dest = (char *)buffer;
    while(frames > 0) {
        int32 n = frames > AUDIO_CHUNK ? AUDIO_CHUNK : (int32)frames;
        audioMixChunk(dest, n, (int32)channels, isFloat, swap, format.frame_rate);
        dest += (size_t)n * frameBytes;
        frames -= (size_t)n;
    }
    if((size_t)(dest - (char *)buffer) < size) {
        memset(dest, 0, size - (size_t)(dest - (char *)buffer));
    }
}

static int audioOpen(uint32 fmt) {
    media_raw_audio_format format;
    status_t err;
    media_raw_audio_format got;

    format.frame_rate = 44100.0f;
    format.channel_count = 2;
    format.format = fmt;
    format.byte_order = B_MEDIA_BIG_ENDIAN;
    format.buffer_size = 4096;
    audioPlayer = new BSoundPlayer(&format, "Time Pilot", audioHook, NULL, NULL);
    if(audioPlayer == NULL) {
        return 0;
    }
    err = audioPlayer->InitCheck();
    if(err != B_OK) {
        fprintf(stderr, "Time Pilot: audio init failed (%ld)\n", err);
        delete audioPlayer;
        audioPlayer = NULL;
        return 0;
    }
    audioPlayer->SetVolume(1.0f);
    audioRun = 1;
    audioAtomic(&audioRun, 0);
    err = audioPlayer->Start();
    if(err != B_OK) {
        audioRun = 0;
        fprintf(stderr, "Time Pilot: audio start failed (%ld)\n", err);
        delete audioPlayer;
        audioPlayer = NULL;
        return 0;
    }
    audioPlayer->SetHasData(true);
    got = audioPlayer->Format();
    fprintf(stderr, "Time Pilot: audio %.0f Hz %lu ch fmt %#lx\n",
            got.frame_rate, got.channel_count, got.format);
    return 1;
}

static void audioBeCleanup(void) {
    BSoundPlayer *player;
    uint32 i;

    audioRun = 0;
    audioAtomic(&audioRun, 0);
    player = audioPlayer;
    audioPlayer = NULL;
    if(player != NULL) {
        player->Stop();
        delete player;
    }
    audioIsInit = 0;
    for(i = 0; i < AUDIO_MAX_CHANNELS; i++) {
        audioResetChan(i);
    }
}

static void audioBeInit(void) {
    uint32 i;

    if(audioPlayer != NULL) {
        return;
    }
    for(i = 0; i < AUDIO_MAX_CHANNELS; i++) {
        audioResetChan(i);
    }
    audioNextOneShot = 0;
    audioRocketRetrigger = 0;
    audio_channel = 0;
    audioIsInit = 0;
    if(!audioOpen(media_raw_audio_format::B_AUDIO_SHORT) &&
            !audioOpen(media_raw_audio_format::B_AUDIO_FLOAT)) {
        return;
    }
    audioIsInit = 1;
}

static int32_t audioBeIsPlaying(int32_t source) {
    if(!audioIsInit) {
        return 0;
    }
    audioExpire();
    return audioFind(source) != ~(uint32)0;
}

static void audioBePlay(int32_t source) {
    const AudioCue *cue;
    uint32 channelIndex;
    uint32 previous;
    uint32 other;

    if(!audioIsInit || source < 0 || source >= AUDIO_SOURCE_COUNT) {
        return;
    }
    audioExpire();
    cue = &audioCues[source];
    if(cue->loops) {
        if(source == AUDIO_ROCKET_FLY &&
                audioCh[0].source >= AUDIO_BOSSL0 &&
                audioCh[0].source <= AUDIO_BOSSL3) {
            return;
        }
        if(audioCh[0].source != source) {
            audioBegin(source, 0);
        }
        return;
    }
    if(cue->singleInstance && audioFind(source) != ~(uint32)0) {
        return;
    }
    previous = audioFind(source);
    if(previous != ~(uint32)0) {
        if(source == AUDIO_BIG_EXPLOSION || source == AUDIO_ENEMY_EXPLODE ||
                source == AUDIO_WAPON_EXPLODE) {
            audioBegin(source, previous);
            return;
        }
        audioStopChan(previous);
    }
    if(cue->forcePreferred) {
        channelIndex = (uint32)cue->preferred - 1;
        if(channelIndex >= AUDIO_MAX_CHANNELS) {
            return;
        }
        if(audioCh[channelIndex].source == source) {
            return;
        }
        audioStopChan(channelIndex);
    } else {
        channelIndex = 1 + (audioNextOneShot % 2);
        audioNextOneShot++;
        other = channelIndex == 1 ? 2 : 1;
        if(audioCh[other].source == AUDIO_NONE ||
                (audioCh[channelIndex].source != AUDIO_NONE &&
                 audioPriority((int32)audioCh[other].source) <
                 audioPriority((int32)audioCh[channelIndex].source))) {
            channelIndex = other;
        }
        if(audioCh[channelIndex].source != AUDIO_NONE &&
                audioPriority((int32)audioCh[channelIndex].source) > audioPriority(source)) {
            return;
        }
        audioStopChan(channelIndex);
    }
    audioBegin(source, channelIndex);
}

static void audioBeStop(int32_t source) {
    uint32 channelIndex;

    channelIndex = audioFind(source);
    if(channelIndex != ~(uint32)0) {
        audioStopChan(channelIndex);
    }
}

static void audioBeCombat(int32_t bossSource, uint32_t rockets) {
    int32 target;

    target = AUDIO_NONE;
    if(bossSource >= AUDIO_BOSSL0 && bossSource <= AUDIO_BOSSL3) {
        target = bossSource;
    } else if(rockets) {
        target = AUDIO_ROCKET_FLY;
    }
    if(!audioIsInit) {
        audioRocketRetrigger = 0;
        return;
    }
    if(target == AUDIO_NONE) {
        if(audioCh[0].loops) {
            audioStopChan(0);
        }
    } else if(audioCh[0].source != target ||
              (target == AUDIO_ROCKET_FLY && audioRocketRetrigger)) {
        audioBegin(target, 0);
    }
    audioRocketRetrigger = 0;
}

static void audioBeRocket(void) {
    audioRocketRetrigger = 1;
}

extern "C" {

    void
    beosAnimatePalette(void) {
    }

    void
    beosBeginPlayfieldFrame(void) {
        beFill(0, 0, SCREEN_PLAYAREA_RIGHT, SCREEN_PLAYAREA_BOTTOM,
               TP_COLOR_SKY0 + activeSky, 0);
        /* This fill is not an update rect. The first such frame, and any sky
           change, has to refresh the whole playfield on the card. Later frames
           refresh the previous sprite rects instead. */
        beThisPlayfield = 1;
        if(!beLastPlayfield || bePlaySky != (uint32)activeSky) {
            beForcePlayfield = 1;
        }
        bePlaySky = (uint32)activeSky;
    }

    void
    beosTransitionFill(const Rect *rect, uint32_t color) {
        if(rect == NULL) {
            return;
        }
        beFill(rect->left, rect->top, rect->right - rect->left,
               rect->bottom - rect->top, color, 0);
        /* The wipe does not record rects. Copy the whole card on the next blit. */
        bePaintAll = 1;
    }

    void
    beosBlitToScreen(Rect *srcCopyRect) {
        UNUSED(srcCopyRect);
    }

    void
    beosCleanup(void) {
        status_t status;

        if(beThread < 0) {
            return;
        }
        beClosing = 1;
        if(be_app != NULL) {
            be_app->PostMessage(B_QUIT_REQUESTED);
        }
        wait_for_thread(beThread, &status);
        beThread = -1;
        beWindow = NULL;
        beView = NULL;
        beBitmap = NULL;
        free(beBuffer);
        beBuffer = NULL;
        baseAddr = NULL;
        rowBytes = 0;
    }

    void
    beosClearScreen(void) {
        if(baseAddr == NULL) {
            return;
        }
        memset(baseAddr, beosMapColor(TP_COLOR_BLACK),
               (size_t)rowBytes * SCREENH);
    }

    void
    beosFill(int32_t X, int32_t Y, int32_t W, int32_t H, uint32_t color) {
        beFill(X, Y, W, H, color, 1);
    }

    void
    beosHideMenuBar(void) {
    }

    int32_t
    beosInit(void) {
        beBuffer = (unsigned char *)malloc((size_t)SCREENW * SCREENH);
        if(beBuffer == NULL) {
            return 0;
        }
        baseAddr = beBuffer;
        rowBytes = SCREENW;
        spriteClipRect.top = 0;
        spriteClipRect.left = 0;
        spriteClipRect.bottom = SCREEN_PLAYAREA_BOTTOM;
        spriteClipRect.right = SCREEN_PLAYAREA_RIGHT;
        memset(beBuffer, 0, (size_t)SCREENW * SCREENH);

        beReady = create_sem(0, "time pilot ready");
        beThread = spawn_thread(beRun, "time pilot", B_NORMAL_PRIORITY, NULL);
        if(beReady < 0 || beThread < 0) {
            return 0;
        }
        resume_thread(beThread);
        acquire_sem(beReady);
        if(!beOk) {
            return 0;
        }
        return 1;
    }

    uint8_t
    beosMapColor(uint32_t logicalColor) {
        if(logicalColor < TP_NUM_COLORS) {
            return beColorLut[logicalColor];
        }
        return (uint8_t)(logicalColor & 0xff);
    }

    uint32_t
    beosRepeatColor(uint32_t logicalColor) {
        uint32_t byte;

        byte = beosMapColor(logicalColor);
        return byte | (byte << 8) | (byte << 16) | (byte << 24);
    }

    unsigned char *
    beosScreenAddress(void) {
        return baseAddr;
    }

    void
    beosSetPaletteFromResource(int32_t res_id) {
        UNUSED(res_id);
    }

    int32_t
    beosSetScale(int32_t scale) {
        UNUSED(scale);
        return 1;
    }

    int32_t
    beosShowErrorDialog(const char *errorMessage) {
        fprintf(stderr, "Time Pilot: %s\n", errorMessage);
        return 0;
    }

    void
    beosShowMenuBar(void) {
    }

    int32_t
    beosTrackDynamicRect(const Rect *rect) {
        UNUSED(rect);
        return 0;
    }

    void
    beosUpdate(WindowPtr screen) {
        bigtime_t now;

        UNUSED(screen);
        now = system_time();
        if(beNext == 0) {
            beNext = now;
        }
        if(beNext > now) {
            snooze_until(beNext, B_SYSTEM_TIMEBASE);
        }
        beNext += 16667;
        beBlit();
    }

    void
    audioCleanup(void) {
        audioBeCleanup();
    }

    void
    audioInit(void) {
        audioBeInit();
    }

    int32_t
    audioIsSourcePlaying(int32_t source) {
        return audioBeIsPlaying(source);
    }

    void
    audioPlaySource(int32_t source) {
        audioBePlay(source);
    }

    void
    audioStopSource(int32_t source) {
        audioBeStop(source);
    }

    void
    audioUpdateCombatLoop(int32_t bossSource, uint32_t rockets) {
        audioBeCombat(bossSource, rockets);
    }

    void
    audioRocketLaunched(void) {
        audioBeRocket();
    }

    void
    inputCheckForJoy(int32_t startStickNum) {
        UNUSED(startStickNum);
        inputUsingJoystick = -1;
    }

    static void
    beReadChar(void) {
        rawKey = 0;
        if(beCharReady) {
            rawKey = beChar;
            beCharReady = 0;
        }
    }

    static uint32
    beReadKeys(void) {
        return beHeld;
    }

    void
    inputInGame(void) {
        uint32_t angle;
        uint32_t desiredPlayerAngle;

        if(!--readFrameStall) {
            readFrameStall = KEY_READ_RATE;
            keyMask = beReadKeys();
            inputMask = keyMask;

            if(demoAttractMode) {
                if(inputMask) {
                    inputMask = INPUT_QUIT;
                } else {
                    inputMask = demoAttractBuffer[demoAttractIndex++];
                    if(demoAttractIndex == demoAttractLength) {
                        inputMask = INPUT_QUIT;
                    }
                }
            }

            inputMaskDebounced = (inputMask ^ inputMaskPrev) & inputMask;
            inputMaskPrev = inputMask;

            if(inputMask & INPUT_MASK_MOVEMENT) {
                angle = inputMask & 15;
                if(angle) {
                    desiredPlayerAngle = (uint32_t)playerJoyAngles[angle];
                    if(desiredPlayerAngle != playerAngle) {
                        desiredPlayerAngle = (desiredPlayerAngle - playerAngle) & 31;
                        if(desiredPlayerAngle & 16) {
                            inputMask |= INPUT_ROTATE_LEFT;
                        } else {
                            inputMask |= INPUT_ROTATE_RIGHT;
                        }
                    }
                }
            }

            if(inputMask & INPUT_ROTATE_LEFT) {
                playerAngle = (playerAngle - 1) & 31;
            }
            if(inputMask & INPUT_ROTATE_RIGHT) {
                playerAngle = (playerAngle + 1) & 31;
            }
            if(keyMask & INPUT_FIRE || inputMaskDebounced & INPUT_FIRE) {
                if(!bulletTimer) {
                    bulletTimer = PLAYER_BULLET_FIRE_TIMER;
                }
            }
            if(inputMaskDebounced & INPUT_PAUSE) {
                uiPause();
            }
            if(inputMask & INPUT_QUIT) {
                exitGameMask |= EXIT_USER_QUIT;
            }
        }
    }

    void
    inputInUI(void) {
        beReadChar();
        keyMask = beReadKeys();
        inputMask = keyMask;
        inputMaskDebounced = (inputMask ^ inputMaskPrev) & inputMask;
        inputMaskRepeat = inputMask;

        if(inputMask & inputMaskPrev) {
            if(inputRepeatRate) {
                inputMaskRepeat &= ~inputMaskPrev;
                inputRepeatRate--;
            } else {
                inputRepeatRate = INPUT_REPEAT_RATE;
            }
        } else {
            inputRepeatRate = INPUT_REPEAT_RATE;
        }
        inputMaskPrev = inputMask;
    }

    uint32_t
    inputReadJoystick(void) {
        return 0;
    }

}
