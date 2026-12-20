#-----------------------------------------------------------------------------
# makefile
# Part of Time Pilot, the 1982 arcade game remake
#
# Stefan Wessels, 2024
# This is free and unencumbered software released into the public domain.

CC = cc
CFLAGS = -O -I/NextDeveloper/Headers
LIBS = -lNeXT_s -lsys_s
APP = TimePilot.app
ICON = -sectcreate __ICON __header icon.hdr -sectcreate __ICON app pilot.tif \
       -segprot __ICON r r

COMMON = ai.o collide.o data.o erase.o globals.o input.o next.o print.o screen.o \
         sound.o sprite.o sprites.o text.o things.o ui.o update.o
CACHED = $(COMMON) cache_draw.o cache_game.o scene.o bands.o double.o
NORMAL = $(COMMON) draw.o game.o
HEADERS = ai.h audio.h bands.h collide.h data.h double.h draw.h erase.h game.h \
          globals.h input.h next.h print.h resids.h scene.h screen.h sprite.h \
          text.h things.h tp_types.h ui.h update.h

all: $(APP)/TimePilot
	test -d $(APP)/sounds || mkdir $(APP)/sounds
	set -- sounds/*.snd; test "$$#" -eq 20 || { echo "Expected 20 sounds in sounds/"; exit 1; }
	cp sounds/*.snd $(APP)/sounds/

timepilot1x: 1x/$(APP)/TimePilot
	test -d 1x/$(APP)/sounds || mkdir 1x/$(APP)/sounds
	set -- sounds/*.snd; test "$$#" -eq 20 || { echo "Expected 20 sounds in sounds/"; exit 1; }
	cp sounds/*.snd 1x/$(APP)/sounds/

$(APP)/TimePilot: pilot.m $(CACHED) $(HEADERS) icon.hdr pilot.tif makefile
	test -d $(APP) || mkdir $(APP)
	$(CC) $(CFLAGS) -DCACHE_2X -o $@ pilot.m $(CACHED) $(ICON) $(LIBS)

1x/$(APP)/TimePilot: pilot.m $(NORMAL) $(HEADERS) icon.hdr pilot.tif makefile
	test -d 1x || mkdir 1x
	test -d 1x/$(APP) || mkdir 1x/$(APP)
	$(CC) $(CFLAGS) -o $@ pilot.m $(NORMAL) $(ICON) $(LIBS)

$(COMMON) draw.o game.o cache_draw.o cache_game.o scene.o bands.o double.o: $(HEADERS) makefile

cache_draw.o: draw.c
	$(CC) $(CFLAGS) -DCACHE_2X -c draw.c -o $@

cache_game.o: game.c
	$(CC) $(CFLAGS) -DCACHE_2X -c game.c -o $@

sound.o: sound.m
	$(CC) $(CFLAGS) -c sound.m

.c.o:
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(CACHED) draw.o game.o
	rm -f $(APP)/TimePilot $(APP)/sounds/*.snd
	rm -f 1x/$(APP)/TimePilot 1x/$(APP)/sounds/*.snd
	@rmdir $(APP)/sounds $(APP) 2>/dev/null || true
	@rmdir 1x/$(APP)/sounds 1x/$(APP) 1x 2>/dev/null || true
