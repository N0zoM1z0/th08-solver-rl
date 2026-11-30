// Boot test for the native host: runs th08.exe, navigates the title menus to
// Game Start with the chosen difficulty and shot, holds Shoot in the stage,
// and reports Supervisor state changes and frame rates.
// Usage: th08boot <game-dir> [frames] [difficulty] [shot]
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "game.h"
#include "runtime.h"

static uint64_t g_limit = 600;
static int g_difficulty = 0, g_shot = 2;
static int32_t g_last_state = -100, g_last_screen = -100;
static uint64_t g_game_start_frame;
static struct timespec g_t0, g_game_t0;

static double since(const struct timespec *t0) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (t.tv_sec - t0->tv_sec) + (t.tv_nsec - t0->tv_nsec) * 1e-9;
}

// One menu step: move the cursor towards `target`, then confirm. Keys are
// tapped on every fourth frame so that each tap is a fresh press.
static void menu_step(uint32_t title, int target, int horizontal) {
    if (RD32(title + TITLE_currentScreenState) != 1 || g_frame % 4) return;
    int cursor = RD32(title + TITLE_cursor);
    if (cursor < target) g_keys[horizontal ? DIK_RIGHT : DIK_DOWN] = 0x80;
    else if (cursor > target) g_keys[horizontal ? DIK_LEFT : DIK_UP] = 0x80;
    else g_keys[DIK_Z] = 0x80;
}

static void hook(void) {
    int32_t s = supervisor_state();
    if (s != g_last_state) {
        fprintf(stderr, "[boot] frame %llu: supervisor state %d (wanted %d), rng %u, %.3f s\n",
                (unsigned long long)g_frame, s, supervisor_wanted_state(), rng_seed(), since(&g_t0));
        if (s == SUPERVISOR_GAME && !g_game_start_frame) {
            g_game_start_frame = g_frame;
            clock_gettime(CLOCK_MONOTONIC, &g_game_t0);
            fprintf(stderr, "[boot] game: difficulty %d, character %u, shot %u, stage %d\n",
                    RD32(G_GAME_MANAGER + GM_difficulty), RDU8(G_GAME_MANAGER + GM_character),
                    RDU8(G_GAME_MANAGER + GM_shotType), RD32(G_GAME_MANAGER + GM_currentStage));
        }
        g_last_state = s;
    }
    if (s == SUPERVISOR_TITLE) {
        uint32_t title = RDU32(G_TITLE_SCREEN);
        if (title) {
            int32_t screen = RD32(title + TITLE_currentScreen);
            if (screen != g_last_screen) {
                fprintf(stderr, "[boot] frame %llu: title screen %d\n", (unsigned long long)g_frame, screen);
                g_last_screen = screen;
            }
            if (screen == TITLE_START_MENU) menu_step(title, 0, 0);
            else if (screen == TITLE_DIFFICULTY_SELECT) menu_step(title, g_difficulty, 0);
            else if (screen == TITLE_CHARACTER_SELECT) menu_step(title, g_shot, 1);
        }
    } else if (s == SUPERVISOR_GAME) {
        g_keys[DIK_Z] = 0x80;
        uint64_t n = g_frame - g_game_start_frame;
        if (n && n % 600 == 0) {
            uint32_t glb = RDU32(G_GAME_MANAGER + GM_globals);
            fprintf(stderr,
                    "[boot] game frame %llu: stage %d, gameplay frame %u, menu %u, player state %d at (%.1f, %.1f), "
                    "lives %.0f bombs %.0f power %.0f deaths %.0f, %.0f frames/s\n",
                    (unsigned long long)n, RD32(G_GAME_MANAGER + GM_currentStage),
                    RDU32(G_GAME_MANAGER + GM_gameplayFrameCounter), RDU8(G_GAME_MANAGER + GM_isInGameMenu),
                    RD8(G_PLAYER + PL_playerState), RDF(G_PLAYER + PL_position), RDF(G_PLAYER + PL_position + 4),
                    glb ? RDF(glb + GLB_livesRemaining) : -1, glb ? RDF(glb + GLB_bombsRemaining) : -1,
                    glb ? RDF(glb + GLB_playerPower) : -1, glb ? RDF(glb + GLB_deaths) : -1, n / since(&g_game_t0));
        }
    }
    if (g_frame >= g_limit) {
        fprintf(stderr, "[boot] stop at frame %llu after %.3f s (%u presents, %u textures)\n",
                (unsigned long long)g_frame, since(&g_t0), g_present_count, g_textures_created);
        fflush(stderr);
        _exit(0);
    }
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <game-dir> [frames] [difficulty] [shot]\n", argv[0]);
        return 2;
    }
    if (argc > 2) g_limit = strtoull(argv[2], 0, 10);
    if (argc > 3) g_difficulty = atoi(argv[3]);
    if (argc > 4) g_shot = atoi(argv[4]);
    clock_gettime(CLOCK_MONOTONIC, &g_t0);
    runtime_set_frame_hook(hook);
    return runtime_run(argv[1]);
}
