// Addresses of the Japanese TH08 1.00d executable and accessors for the live
// game image. Global addresses come from the source reconstruction's
// config/globals.csv and config/reccmp-globals.csv; field offsets are generated
// into th08_layout.h. Accessors are valid only inside the frame hook of the
// process that runs the game.
#pragma once
#include <stdint.h>
#include "th08_layout.h"

#define RD8(a) (*(volatile int8_t *)(uintptr_t)(a))
#define RDU8(a) (*(volatile uint8_t *)(uintptr_t)(a))
#define RD16(a) (*(volatile int16_t *)(uintptr_t)(a))
#define RDU16(a) (*(volatile uint16_t *)(uintptr_t)(a))
#define RD32(a) (*(volatile int32_t *)(uintptr_t)(a))
#define RDU32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define RDF(a) (*(volatile float *)(uintptr_t)(a))

// ---- Globals
#define G_ENEMY_MANAGER 0x00577f20u
#define G_BULLET_MANAGER 0x00f54e90u
#define G_GUI 0x0160f428u
#define G_GAME_MANAGER 0x0160f508u
#define G_RNG 0x0164d520u            // Rng: u16 seed, then the generation count
#define G_CUR_FRAME_INPUT 0x0164d528u
#define G_LAST_FRAME_INPUT 0x0164d530u
#define G_CHAIN 0x0164f548u
#define G_ITEM_MANAGER 0x01653648u
#define G_GAME_WINDOW 0x017ce700u
#define G_SUPERVISOR 0x017ce758u
#define G_PLAYER 0x017d5ef8u
#define G_REPLAY_MANAGER 0x018b8a28u // ReplayManager*
#define G_TITLE_SCREEN 0x018bde08u   // TitleScreen*

// Supervisor::curState values (src/Supervisor.hpp)
enum {
    SUPERVISOR_INIT = 0, SUPERVISOR_TITLE = 1, SUPERVISOR_GAME = 2, SUPERVISOR_GAME_REINIT = 3,
    SUPERVISOR_EXIT2 = 4, SUPERVISOR_RESULT = 5, SUPERVISOR_RESULT_FROM_GAME = 6, SUPERVISOR_FINISH_REPLAY = 7,
    SUPERVISOR_MUSIC_ROOM = 8, SUPERVISOR_ENDING = 9, SUPERVISOR_RESTART = 10, SUPERVISOR_SPELL_PRACTICE_RESTART = 11,
    SUPERVISOR_NEXT_STAGE_WEIRD = 12,
};

// TitleScreen::currentScreen values (src/TitleScreen.hpp)
enum {
    TITLE_START_MENU = 0, TITLE_OPTION = 2, TITLE_KEY_CONFIG = 3, TITLE_DIFFICULTY_SELECT = 4,
    TITLE_CHARACTER_SELECT = 5, TITLE_REPLAY = 7, TITLE_DIFFICULTY_SELECT_PRACTICE = 8,
    TITLE_CHARACTER_SELECT_PRACTICE = 9, TITLE_PRACTICE_STAGE_SELECT = 11, TITLE_DIFFICULTY_SELECT_EXTRA = 12,
    TITLE_CHARACTER_SELECT_EXTRA = 13, TITLE_SPELL_STAGE_SELECT = 16, TITLE_SPELL_CARD_SELECT = 17,
};

// DirectInput key codes the game reads (Controller::GetInput)
enum {
    DIK_ESCAPE = 0x01, DIK_Q = 0x10, DIK_R = 0x13, DIK_RETURN = 0x1c, DIK_LCONTROL = 0x1d, DIK_S = 0x1f,
    DIK_D = 0x20, DIK_LSHIFT = 0x2a, DIK_Z = 0x2c, DIK_X = 0x2d, DIK_HOME = 0xc7, DIK_UP = 0xc8,
    DIK_LEFT = 0xcb, DIK_RIGHT = 0xcd, DIK_DOWN = 0xd0,
};

static inline int32_t supervisor_state(void) { return RD32(G_SUPERVISOR + SUP_curState); }
static inline int32_t supervisor_wanted_state(void) { return RD32(G_SUPERVISOR + SUP_wantedState); }
static inline uint16_t rng_seed(void) { return RDU16(G_RNG); }
