// Screen-equivalent observation of the headless game (layout in protocol.hpp).
//
// The observation holds what a player sees: the player, bullets, lasers and
// enemy bodies with their true hitboxes, and HUD values. It never reads script
// state (ECL contexts, timelines, RNG) or the session's forecasts.
#pragma once
#include "modern/headless/session.hpp"
#include "protocol.hpp"

namespace th08rl {

// Input bits of one action: 9 directions x focus, Shoot always held.
std::uint16_t action_input(int action);

// Fills obs[OBS_DIM] from the state after the most recent update. Returns the
// state's danger: sum over lethal bullets, enemy bodies and active lasers of
// exp(-gap / 6 px), gap being the distance between hitbox edges (0 on contact).
float build_observation(th08::headless::Session &session, const th08::headless::State &state, int last_action,
                       float *obs);

}  // namespace th08rl
