# 32-bit Linux build of the TH08 native host and its programs.
CC ?= gcc
CFLAGS ?= -O2 -g -Wall -Wno-misleading-indentation
# -m32: the PE image runs natively; -mstackrealign: game code calls the stubs
# with 4-byte stack alignment; no PIE so 0x400000 stays free for the image;
# SSE math so host code leaves the game's x87 state alone.
ARCHFLAGS = -m32 -mstackrealign -fno-pie -no-pie -D_FILE_OFFSET_BITS=64 -fno-omit-frame-pointer -msse2 -mfpmath=sse
BUILD ?= ../build/retail_host

all: $(BUILD)/th08boot $(BUILD)/th08replay

$(BUILD)/th08boot: runtime.c boot.c runtime.h game.h th08_layout.h | $(BUILD)
	$(CC) $(CFLAGS) $(ARCHFLAGS) -o $@ runtime.c boot.c -lm

$(BUILD)/th08replay: runtime.c replay.c runtime.h game.h th08_layout.h | $(BUILD)
	$(CC) $(CFLAGS) $(ARCHFLAGS) -o $@ runtime.c replay.c -lm

$(BUILD):
	mkdir -p $@

clean:
	rm -f $(BUILD)/th08boot $(BUILD)/th08replay

.PHONY: all clean
