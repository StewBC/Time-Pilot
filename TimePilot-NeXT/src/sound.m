//-----------------------------------------------------------------------------
// sound.m
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

/* NeXTSTEP 3.3 Sound Kit. The AppKit event loop delivers all replies. */
#import <soundkit/NXSoundOut.h>
#import <soundkit/NXPlayStream.h>
#import <sound/soundstruct.h>
#import <objc/NXBundle.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/param.h>
#include "globals.h"
#include "audio.h"
#include "resids.h"

#define CLIPS (AUDIO_WAVE_START + 1)
#define BUFFER_BYTES 1024

static const struct {
    const char *name;
    int loop;
} sources[CLIPS] = {
    {"big_explosion", 0}, {"bomb", 0}, {"bossl0", 1}, {"bossl1", 1},
    {"bossl2", 1}, {"bossl3", 1}, {"coindrop", 0}, {"enemy_explode", 0},
    {"enemy_shoot", 0}, {"extra_life", 0}, {"game_start", 0}, {"highscore", 1},
    {"next_level", 0}, {"pickup", 0}, {"player_shoot", 0}, {"rocket_fly", 1},
    {"rocket_launch", 0}, {"timewarp", 0}, {"wapon_explode", 0}, {"wave_start", 0}
};

typedef struct {
    short *pcm;
    int bytes, starts;
} Clip;

typedef struct {
    NXPlayStream *stream;
    Clip *clip;
    int tag;
} Voice;

static Clip bank[CLIPS];
static Voice voices[AUDIO_CHANNELS];
static int count, serial, peak, full, errors, underruns;
static NXSoundOut *device;
static id listener;
static FILE *logFile;

/* Load the entire bank before starting the clock. Never access NFS from
 * a game tick, even when the AI repeatedly requests a missing boss loop. */
static int readClip(FILE *f, Clip *clip)
{
    SNDSoundStruct hdr;
    short *pcm;
    if(fread(&hdr, sizeof(hdr), 1, f) != 1 || hdr.magic != SND_MAGIC ||
       hdr.dataFormat != SND_FORMAT_LINEAR_16 || hdr.samplingRate != 22050 ||
       hdr.channelCount != 1 || hdr.dataLocation != 32 ||
       hdr.dataSize <= 0 || hdr.dataSize > 1024 * 1024 || hdr.dataSize % 2 ||
       fseek(f, hdr.dataLocation, SEEK_SET)) return 0;
    pcm = malloc(hdr.dataSize);
    if(!pcm) return 0;
    if(fread(pcm, 1, hdr.dataSize, f) != hdr.dataSize || getc(f) != EOF || ferror(f)) {
        free(pcm);
        return 0;
    }
    clip->pcm = pcm;
    clip->bytes = hdr.dataSize;
    return 1;
}

static int loadBank(void)
{
    char path[MAXPATHLEN], *base;
    int i, loaded = 0;
    const char *dir = [[NXBundle mainBundle] directory];
    if(!dir || !*dir || strlen(dir) + sizeof("/sounds/") > sizeof(path)) return 0;
    sprintf(path, "%s/sounds/", dir);
    if(logFile) fprintf(logFile, "audio directory %s\n", path);
    base = path + strlen(path);
    for(i = 0; i < CLIPS; i++) {
        FILE *f;
        if(base - path + sizeof(".snd") + strlen(sources[i].name) > sizeof(path))
            continue;
        sprintf(base, "%s.snd", sources[i].name);
        f = fopen(path, "rb");
        if(f && readClip(f, &bank[i])) loaded++;
        else if(logFile) fprintf(logFile, "audio skipping %s\n", path);
        if(f) fclose(f);
    }
    return loaded;
}

static void stop(Voice *v)
{
    v->clip = NULL;
    [v->stream abort:nil];
    if([v->stream lastError]) errors++;
}

static int enqueue(Voice *v)
{
    if(![v->stream playBuffer:v->clip->pcm size:v->clip->bytes tag:v->tag])
        return 1;
    errors++;
    stop(v);
    return 0;
}

/* An old completion can arrive after abort and reuse of the same stream. */
static Voice *current(id sender, int tag)
{
    int i;
    for(i = 0; i < count; i++) {
        Voice *v = &voices[i];
        if(v->stream == sender && v->clip && v->tag == tag) return v;
    }
    return NULL;
}

@interface PilotAudio:Object
@end
@implementation PilotAudio
- soundStream:sender didStartBuffer:(int)tag
{
    Voice *v = current(sender, tag);
    if(v) v->clip->starts++;
    return self;
}
- soundStream:sender didCompleteBuffer:(int)tag
{
    Voice *v = current(sender, tag);
    if(v) {
        if(!errors && sources[v->clip - bank].loop) enqueue(v);
        else v->clip = NULL;
    }
    return self;
}
- soundStreamDidUnderrun:sender
{
    underruns++;
    return self;
}
- soundStreamDidAbort:sender deviceReserved:(BOOL)reserved
{
    int i;
    if(reserved) {
        errors++;
        for(i = 0; i < count; i++)
            if(voices[i].stream == sender) voices[i].clip = NULL;
    }
    return self;
}
@end

static int openStreams(void)
{
    NXSoundParameters *format;
    SNDSoundStruct hdr;
    [NXSoundDevice setUseSeparateThread:NO];
    [NXSoundDevice setTimeout:1500];
    device = [[NXSoundOut alloc] init];
    if(!device || [device isReserved]) return 0;
    memset(&hdr, 0, sizeof(hdr));
    hdr.magic = SND_MAGIC;
    hdr.dataFormat = SND_FORMAT_LINEAR_16;
    hdr.channelCount = 1;
    hdr.samplingRate = 22050;
    hdr.dataLocation = sizeof(hdr);
    listener = [[PilotAudio alloc] init];
    if(!listener) return 0;
    format = [[NXSoundParameters alloc] initFromSoundStruct:&hdr];
    if(!format) return 0;
    while(count < AUDIO_CHANNELS) {
        NXPlayStream *s = [[NXPlayStream alloc] initOnDevice:device withParameters:format];
        if(!s) break;
        [s setDelegate:listener];
        if([s activate]) {
            [s free];
            break;
        }
        voices[count++].stream = s;
    }
    [format free];
    return count && ![device setBufferSize:BUFFER_BYTES] && [device bufferSize] == BUFFER_BYTES;
}

void audioInit(FILE *log)
{
    int loaded;
    logFile = log;
    loaded = loadBank();
    if(!loaded || !openStreams()) {
        if(logFile) fprintf(logFile, "audio silent (%d clips loaded)\n", loaded);
        audioCleanup();
        return;
    }
    if(logFile) fprintf(logFile, "audio %d clips, %d streams\n", loaded, count);
}

int16_t audioIsSourcePlaying(int16_t source)
{
    int i;
    if(source < 0 || source >= CLIPS) return 0;
    for(i = 0; i < count; i++)
        if(voices[i].clip == &bank[source]) return 1;
    return 0;
}

void audioPlaySource(int16_t source)
{
    int i, busy = 0;
    Voice *idle = NULL;
    /* A lost device must not turn a boss request into a timeout every tick. */
    if(errors || source < 0 || source >= CLIPS || !bank[source].pcm) return;
    /* Mac single-instance cues ignore a retrigger. Explosions, enemy fire
     * and other one-shots can overlap earlier copies of themselves. */
    if((sources[source].loop || source == AUDIO_PLAYER_SHOOT ||
        source == AUDIO_GAME_START || source == AUDIO_TIMEWARP) &&
        audioIsSourcePlaying(source)) return;
    for(i = 0; i < count; i++) {
        if(voices[i].clip) busy++;
        else if(!idle) idle = &voices[i];
    }
    if(!idle) {
        full++;
        return;
    }
    idle->clip = &bank[source];
    serial = serial == INT_MAX ? 1 : serial + 1;
    idle->tag = serial;
    /* Queue one period ahead so dispatch latency cannot open a loop gap. */
    if(!enqueue(idle)) return;
    if(sources[source].loop && !enqueue(idle)) return;
    if(busy + 1 > peak) peak = busy + 1;
}

void audioStopSource(int16_t source)
{
    int i;
    if(source < 0 || source >= CLIPS) return;
    for(i = 0; i < count; i++)
        if(voices[i].clip == &bank[source]) stop(&voices[i]);
}

void audioCleanup(void)
{
    int i;
    if(count && logFile) {
        fprintf(logFile, "audio peak %d full %d errors %d underruns %d\n",
                peak, full, errors, underruns);
        for(i = 0; i < CLIPS; i++)
            if(bank[i].starts)
                fprintf(logFile, "%s starts %d\n", sources[i].name, bank[i].starts);
    }
    for(i = 0; i < count; i++) {
        [voices[i].stream setDelegate:nil];
        if(voices[i].clip) stop(&voices[i]);
        [voices[i].stream free];
    }
    count = peak = full = errors = underruns = 0;
    [listener free];
    listener = nil;
    [device free];
    device = nil;
    for(i = 0; i < CLIPS; i++)
        if(bank[i].pcm) free(bank[i].pcm);
    memset(bank, 0, sizeof(bank));
    logFile = NULL;
}
