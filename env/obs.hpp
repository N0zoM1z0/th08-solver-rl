// Screen-equivalent observation of the headless game (layout in protocol.hpp).
//
// The observation holds what a player sees: the player, bullets, lasers and
// enemy bodies with their true hitboxes, and HUD values. It never reads script
// state (ECL contexts, timelines, RNG) or the session's forecasts. Motion is
// what the screen shows: velocities, and the change of each bullet and laser
// over the last frame(s); the per-action clearance extrapolates it.
#pragma once
#include "modern/headless/session.hpp"
#include "protocol.hpp"

namespace th08rl {

// Input bits of one action: 9 directions x focus, Shoot always held.
std::uint16_t action_input(int action);
// The input of one frame: the action's, except that during dialogue Shoot is
// released on odd frames. Dialogue advances only on a fresh Shoot press (a
// player taps Z); held Shoot leaves each line to its long timeout, which
// delayed the Stage 1 boss by about 6,500 frames.
std::uint16_t frame_input(int action, const th08::headless::State &state, std::uint32_t frame);

// Fills obs[OBS_DIM] from the state after the most recent update. Returns the
// state's danger: sum over lethal bullets, enemy bodies and active lasers of
// exp(-gap / scale), gap being the distance between hitbox edges (0 on
// contact) and scale set_danger_scale's value (6 px unless set).
void set_danger_scale(float pixels);
// Side-wall proximity of the player: exp(-d_left / 24 px) + exp(-d_right / 24 px)
// within the movement area (x 8..376). Pinned against a side wall, slow sweeps
// trapped the player in the corners (E010).
// The shield, a safety rule applied to a policy's logits (not learned):
// actions whose clearance in `obs` predicts a first contact within `frames`
// frames get logit -1e9 when some action has no contact that soon. Returns
// whether it masked anything. th08rl/ppo.py shield_mask mirrors it.
// With anti_trap, among the actions left it also rules out those whose
// escapes (OBS_ESCAPE) are 0 when another one has some.
// With margin > 0, among those left it then rules out actions passing closer
// than `margin` px to a hazard within 8 frames when another keeps that distance.
bool apply_shield(const float *obs, float *logits, int frames, bool anti_trap = false, float margin = 0);

float wall_proximity(const th08::headless::State &state);
float build_observation(th08::headless::Session &session, const th08::headless::State &state, int last_action,
                       float *obs);

}  // namespace th08rl
