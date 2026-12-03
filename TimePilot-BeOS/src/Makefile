# be.cpp handles the screen, the keys, and the sound.

NAME = TimePilot
TYPE = APP
SRCS = ai.c be.cpp collide.c data.c draw.c erase.c game.c globals.c main.c \
	print.c screen.c sprite.c text.c things.c ui.c update.c \
	audio_data.c tpr.c
# Tracker icons. 32x32 and 16x16, 8-bit. Colour 255 is empty.
# The picture is the upward player ship.
RSRCS = TimePilot.rsrc
LIBS = game media be
LIBPATHS =
SYSTEM_INCLUDE_PATHS =
LOCAL_INCLUDE_PATHS =
OPTIMIZE = NONE

include /boot/develop/etc/makefile-engine

TimePilot.rsrc: icon32.bin icon16.bin
	xres -o TimePilot.rsrc -a ICON:101:BEOS:L:STD_ICON icon32.bin -a MICN:101:BEOS:M:STD_ICON icon16.bin
