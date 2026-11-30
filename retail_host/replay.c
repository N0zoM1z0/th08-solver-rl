// Replay playback test for the native host. The replay to play must be
// staged as <game-dir>/replay/th8_01.rpy (slot No.01, first in the list).
// The program selects it in the title's Replay menu from its first recorded
// stage, lets the game play it back, and prints one JSON line: the score and
// frame count at the end of every played stage and how playback ended.
// Usage: th08replay <game-dir> [max-frames]
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "game.h"
#include "runtime.h"

#define MAX_PLAYED 16
static uint64_t g_limit = 400000;
static struct { int stage; uint32_t score; uint32_t frames; float deaths, bombs; } g_played[MAX_PLAYED];
static int g_nplayed;
static int g_in_game, g_stage = -1;
static uint32_t g_score, g_frames;
static float g_deaths, g_bombs;
static struct timespec g_t0;

static double since(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (t.tv_sec - g_t0.tv_sec) + (t.tv_nsec - g_t0.tv_nsec) * 1e-9;
}

static void finish(const char *how) {
    if (g_in_game && g_stage >= 0 && g_nplayed < MAX_PLAYED) {
        g_played[g_nplayed].stage = g_stage;
        g_played[g_nplayed].score = g_score;
        g_played[g_nplayed].frames = g_frames;
        g_played[g_nplayed].deaths = g_deaths;
        g_played[g_nplayed].bombs = g_bombs;
        g_nplayed++;
    }
    printf("{\"end\": \"%s\", \"frames\": %llu, \"seconds\": %.2f, \"stages\": [", how, (unsigned long long)g_frame, since());
    for (int i = 0; i < g_nplayed; i++)
        printf("%s{\"stage\": %d, \"score\": %u, \"gameplayFrames\": %u, \"deaths\": %.0f, \"bombsUsed\": %.0f}",
               i ? ", " : "", g_played[i].stage, g_played[i].score, g_played[i].frames, g_played[i].deaths, g_played[i].bombs);
    printf("]}\n");
    fflush(stdout);
    _exit(0);
}

static void tap(int key) { if (g_frame % 4 == 0) g_keys[key] = 0x80; }

static void hook(void) {
    int32_t s = supervisor_state();
    if (s == SUPERVISOR_TITLE) {
        if (g_in_game) finish("title");
        uint32_t title = RDU32(G_TITLE_SCREEN);
        if (!title) goto limit;
        int32_t screen = RD32(title + TITLE_currentScreen), state = RD32(title + TITLE_currentScreenState);
        int32_t cursor = RD32(title + TITLE_cursor);
        if (screen == TITLE_START_MENU && state == 1) {
            if (cursor < 4) tap(DIK_DOWN);
            else if (cursor > 4) tap(DIK_UP);
            else tap(DIK_Z);
        } else if (screen == TITLE_REPLAY) {
            // Replay menu states: 1 select replay, 2 select stage, 3 playback mode.
            if (state == 1) { if (cursor > 0) tap(DIK_UP); else tap(DIK_Z); }
            else if (state == 2) tap(DIK_Z);
            else if (state == 3) { if (cursor > 0) tap(DIK_UP); else tap(DIK_Z); }
        }
    } else if (s == SUPERVISOR_GAME) {
        g_in_game = 1;
        int stage = RD32(G_GAME_MANAGER + GM_currentStage);
        if (stage != g_stage) {
            if (g_stage >= 0 && g_nplayed < MAX_PLAYED) {
                g_played[g_nplayed].stage = g_stage;
                g_played[g_nplayed].score = g_score;
                g_played[g_nplayed].frames = g_frames;
                g_played[g_nplayed].deaths = g_deaths;
                g_played[g_nplayed].bombs = g_bombs;
                g_nplayed++;
            }
            g_stage = stage;
        }
        uint32_t glb = RDU32(G_GAME_MANAGER + GM_globals);
        if (glb) {
            g_score = RDU32(glb + GLB_score);
            g_deaths = RDF(glb + GLB_deaths);
            g_bombs = RDF(glb + GLB_bombsUsed);
        }
        g_frames = RDU32(G_GAME_MANAGER + GM_gameplayFrameCounter);
    } else if (g_in_game && s != SUPERVISOR_GAME_REINIT) {
        char how[32];
        snprintf(how, sizeof how, "state-%d", s);
        finish(how);
    }
limit:
    if (g_frame >= g_limit) finish("timeout");
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <game-dir> [max-frames]\n", argv[0]);
        return 2;
    }
    if (argc > 2) g_limit = strtoull(argv[2], 0, 10);
    clock_gettime(CLOCK_MONOTONIC, &g_t0);
    runtime_set_frame_hook(hook);
    return runtime_run(argv[1]);
}
