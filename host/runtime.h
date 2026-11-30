// Interface between the native PE host (runtime.c) and its embedding program.
#pragma once
#include <stdint.h>

// Main-loop iterations so far. Incremented right before the frame hook runs;
// each iteration runs exactly one game calculation (see QPC in runtime.c).
extern uint64_t g_frame;
// Virtual boot time in milliseconds; timeGetTime() returns it plus 1000/60 ms
// per iteration. Supervisor seeds the game RNG from it. Set before runtime_run().
extern uint32_t g_time_base;
// DirectInput keyboard state (DIK codes, 0x80 = pressed) returned to the game by
// GetDeviceState. Cleared before every frame hook; the hook sets the keys that
// the coming calculation will read.
extern uint8_t g_keys[256];
// Win32 TLS slots of the main thread. Slot 0 holds the VC7 CRT per-thread data.
extern void *g_tls[64];
extern int g_trace;
extern uint32_t g_present_count, g_textures_created;

// Called once per main-loop iteration, before the coming calculation.
void runtime_set_frame_hook(void (*hook)(void));
// Load <game_dir>/th08.exe and run it from its entry point. Does not return
// while the game runs; the hook decides when the process exits.
int runtime_run(const char *game_dir);

// Optional SIGPROF sampler over the PE image; prof_dump writes prof.txt.
void prof_start(void);
void prof_dump(void);
