// Observation builder; see obs.hpp and the layout in protocol.hpp.
#include "obs.hpp"

#include "EnemyManager.hpp"
#include "GameManager.hpp"
#include "ItemManager.hpp"
#include "Global.hpp"
#include "Player.hpp"
#include "Spellcard.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace th08rl {
namespace {

constexpr float kFieldW = 384.0f, kFieldH = 448.0f;
constexpr float kPos = 64.0f;    // pixels per unit of relative position
constexpr float kSpeed = 4.0f;   // pixels per frame per unit of velocity
constexpr float kExtent = 16.0f; // pixels per unit of hitbox half extent
constexpr float kClip = 4.0f;    // relative positions are clipped to +-256 px

float clipf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
float g_danger_scale = 6.0f;
float proximity(float gap) { return std::exp(-std::max(gap, 0.0f) / g_danger_scale); }

struct Ranked {
    float gap;
    int index;
};

// Keeps the `k` entries with the smallest gap, ordered by gap.
void nearest(std::vector<Ranked> &v, int k) {
    if ((int)v.size() > k) {
        std::nth_element(v.begin(), v.begin() + k, v.end(),
                         [](const Ranked &a, const Ranked &b) { return a.gap < b.gap; });
        v.resize(k);
    }
    std::sort(v.begin(), v.end(), [](const Ranked &a, const Ranked &b) { return a.gap < b.gap; });
}

}  // namespace

std::uint16_t action_input(int action) {
    // Directions: none, up, down, left, right, up-left, up-right, down-left, down-right.
    static const std::uint16_t dirs[N_DIRECTIONS] = {0x00, 0x10, 0x20, 0x40, 0x80, 0x50, 0x90, 0x60, 0xa0};
    std::uint16_t input = 0x01 | dirs[action % N_DIRECTIONS];  // Shoot
    if (action >= N_DIRECTIONS) input |= 0x04;                 // Focus
    return input;
}

void set_danger_scale(float pixels) { g_danger_scale = pixels; }

bool apply_shield(const float *obs, float *logits, int frames, bool anti_trap, float margin) {
    const float *c = obs + OBS_CLEARANCE_OFFSET;
    const float *esc = obs + OBS_ESCAPE_OFFSET;
    const float limit = float(OBS_HORIZON + 1 - frames) / OBS_HORIZON - 1e-4f;
    bool open[N_ACTIONS], any_safe = false, masked = false;
    for (int i = 0; i < N_ACTIONS; i++) any_safe = any_safe || c[i * OBS_CLEARANCE_FEATURES + 2] < limit;
    for (int i = 0; i < N_ACTIONS; i++) open[i] = !any_safe || c[i * OBS_CLEARANCE_FEATURES + 2] < limit;
    if (anti_trap) {
        // Among the remaining actions, rule out those with no escape when one has some.
        bool any_escape = false;
        for (int i = 0; i < N_ACTIONS; i++) any_escape = any_escape || (open[i] && esc[i] > 1e-6f);
        if (any_escape)
            for (int i = 0; i < N_ACTIONS; i++) open[i] = open[i] && esc[i] > 1e-6f;
    }
    if (margin > 0) {
        // Then a safety margin for forecast errors: among those left, rule out
        // the ones passing closer than `margin` px within 8 frames when one
        // keeps that distance (clearance feature 0 is that gap / 8).
        bool any_wide = false;
        for (int i = 0; i < N_ACTIONS; i++) any_wide = any_wide || (open[i] && c[i * OBS_CLEARANCE_FEATURES] >= margin / 8);
        if (any_wide)
            for (int i = 0; i < N_ACTIONS; i++) open[i] = open[i] && c[i * OBS_CLEARANCE_FEATURES] >= margin / 8;
    }
    for (int i = 0; i < N_ACTIONS; i++)
        if (!open[i]) {
            logits[i] = -1e9f;
            masked = true;
        }
    return masked;
}

float wall_proximity(const th08::headless::State &state) {
    return std::exp(-std::max(state.x - 8.0f, 0.0f) / 24.0f) + std::exp(-std::max(376.0f - state.x, 0.0f) / 24.0f);
}

std::uint16_t frame_input(int action, const th08::headless::State &state, std::uint32_t frame) {
    std::uint16_t input = action_input(action);
    if (state.dialogue_present && (frame & 1)) input &= ~std::uint16_t(0x01);
    return input;
}

float build_observation(th08::headless::Session &session, const th08::headless::State &state, int last_action,
                       float *obs) {
    std::memset(obs, 0, sizeof(float) * OBS_DIM);
    float danger = 0;
    const float px = state.x, py = state.y;
    const float hx = state.hurt_half_x, hy = state.hurt_half_y;
    float *o = obs;

    // ---- Scalars
    const auto *globals = th08::g_GameManager.globals;
    o[0] = (px - kFieldW / 2) / (kFieldW / 2);
    o[1] = (py - kFieldH / 2) / (kFieldH / 2);
    // Lives and bombs (version 12: fixed). No action bombs and an episode ends
    // at its first miss, so they carry nothing for the policy, but they
    // differ between practice mode (8 lives, 3 bombs: where the 4A, Stage 5
    // and Final A members train) and story runs (5-7 lives, 4-6 bombs by
    // then). They stay at the practice-mode values.
    o[2] = 1.0f;
    o[3] = 3 / 8.0f;
    o[4] = globals ? globals->playerPower / 128.0f : 0;
    if (state.player_state >= 0 && state.player_state < 4) o[5 + state.player_state] = 1;
    o[9] = state.youkai ? 1 : 0;
    o[10] = state.spell_active ? 1 : 0;
    o[11] = state.dialogue_present ? 1 : 0;
    o[12] = state.bullets / 512.0f;
    o[13] = state.gauge / 10000.0f;
    o[14] = th08::g_EnemyManager.HasBoss() ? 1 : 0;
    o[15] = state.stage / 8.0f;
    o += OBS_SCALARS;

    // ---- Bullets: the nearest by box gap, and a density grid of all of them
    const auto &bullets = session.bullets();
    std::vector<Ranked> rank;
    rank.reserve(bullets.size());
    float *grid = o + OBS_BULLETS * OBS_BULLET_FEATURES;
    for (int i = 0; i < (int)bullets.size(); i++) {
        const auto &b = bullets[i];
        const float dx = b.x - px, dy = b.y - py;
        const float ex = b.full_width / 2 + hx, ey = b.full_height / 2 + hy;
        rank.push_back({std::max(std::fabs(dx) - ex, std::fabs(dy) - ey), i});
        if (b.state == 1) danger += proximity(rank.back().gap);
        int gx = (int)(b.x / (kFieldW / OBS_GRID)), gy = (int)(b.y / (kFieldH / OBS_GRID));
        if (gx >= 0 && gx < OBS_GRID && gy >= 0 && gy < OBS_GRID) grid[gy * OBS_GRID + gx] += 1;
    }
    for (int i = 0; i < OBS_GRID * OBS_GRID; i++) grid[i] = std::log1p(grid[i]) / 3.0f;
    nearest(rank, OBS_BULLETS);
    for (int j = 0; j < (int)rank.size(); j++) {
        const auto &b = bullets[rank[j].index];
        float *f = o + j * OBS_BULLET_FEATURES;
        f[0] = clipf((b.x - px) / kPos, -kClip, kClip);
        f[1] = clipf((b.y - py) / kPos, -kClip, kClip);
        f[2] = b.vx / kSpeed;
        f[3] = b.vy / kSpeed;
        f[4] = (b.full_width / 2 + hx) / kExtent;
        f[5] = (b.full_height / 2 + hy) / kExtent;
        f[6] = b.state == 1 ? 1 : 0;  // fired (collides); otherwise spawning or despawning
    }
    o += OBS_BULLETS * OBS_BULLET_FEATURES + OBS_GRID * OBS_GRID;

    // ---- Enemy bodies: rectangles the last update tested for lethal contact
    const auto &bodies = session.lethal_regions();
    rank.clear();
    for (int i = 0; i < (int)bodies.size(); i++) {
        const auto &r = bodies[i].bounds;
        const float cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
        const float ex = (r.right - r.left) / 2 + hx, ey = (r.bottom - r.top) / 2 + hy;
        rank.push_back({std::max(std::fabs(cx - px) - ex, std::fabs(cy - py) - ey), i});
        danger += proximity(rank.back().gap);
    }
    nearest(rank, OBS_BODIES);
    for (int j = 0; j < (int)rank.size(); j++) {
        const auto &r = bodies[rank[j].index].bounds;
        float *f = o + j * OBS_BODY_FEATURES;
        f[0] = clipf(((r.left + r.right) / 2 - px) / kPos, -kClip, kClip);
        f[1] = clipf(((r.top + r.bottom) / 2 - py) / kPos, -kClip, kClip);
        f[2] = ((r.right - r.left) / 2 + hx) / (2 * kExtent);
        f[3] = ((r.bottom - r.top) / 2 + hy) / (2 * kExtent);
    }
    o += OBS_BODIES * OBS_BODY_FEATURES;

    // ---- Lasers, in each laser's own frame (u along the beam, v across it)
    const auto &lasers = session.lasers();
    const auto &hitboxes = session.laser_hitboxes();
    struct LaserGeom { float du, dv, half_width, length, c, s; bool active; float until_active; };
    std::vector<LaserGeom> geom(lasers.size());
    rank.clear();
    for (int i = 0; i < (int)lasers.size(); i++) {
        const auto &l = lasers[i];
        const float c = std::cos(l.angle), s = std::sin(l.angle);
        const float rx = px - l.origin_x, ry = py - l.origin_y;
        const float u = rx * c + ry * s, v = -rx * s + ry * c;
        const float u0 = std::min(l.start_offset, l.end_offset), u1 = std::max(l.start_offset, l.end_offset);
        const float du = u < u0 ? u - u0 : u > u1 ? u - u1 : 0;
        bool active = false;
        for (const auto &h : hitboxes) active = active || h.pooled_slot == l.slot;
        geom[i] = {du, v, l.width / 2, u1 - u0, c, s, active,
                   std::max(0, l.hitbox_start_time - l.timer) / 60.0f};
        rank.push_back({std::max(std::fabs(du), std::fabs(v) - l.width / 2), i});
        if (active) danger += proximity(rank.back().gap);
    }
    nearest(rank, OBS_LASERS);
    for (int j = 0; j < (int)rank.size(); j++) {
        const auto &g = geom[rank[j].index];
        float *f = o + j * OBS_LASER_FEATURES;
        f[0] = clipf(g.du / kPos, -kClip, kClip);
        f[1] = clipf(g.dv / kPos, -kClip, kClip);
        f[2] = g.half_width / kExtent;
        f[3] = std::min(g.length / 256.0f, 4.0f);
        f[4] = g.c;
        f[5] = g.s;
        f[6] = g.active ? 1 : 0;
        f[7] = std::min(g.until_active, 4.0f);
    }
    o += OBS_LASERS * OBS_LASER_FEATURES;

    // ---- Previous action
    if (last_action >= 0 && last_action < N_ACTIONS) o[last_action] = 1;
    o += N_ACTIONS;

    // ---- Boss and spell card, as the HUD shows them
    const th08::Enemy *boss = th08::g_EnemyManager.bosses[0];
    if (boss && (boss->flags1 & 1)) {
        o[0] = 1;
        o[1] = clipf((boss->position.x - px) / (kFieldW / 2), -2, 2);
        o[2] = clipf((boss->position.y - py) / (kFieldH / 2), -2, 2);
        o[3] = boss->maxLife > 0 ? clipf(float(boss->life) / float(boss->maxLife), 0, 1) : 0;
    }
    if (state.spell_active) {
        const int limit = th08::g_Spellcard.timeLimit.current;
        o[4] = 1;
        o[5] = limit > 0 ? clipf(float(th08::g_Spellcard.timeRemaining.current) / float(limit), 0, 1) : 0;
    }
    o += OBS_EXTRA;

    // ---- Collidable enemies with their last-frame motion. The lethal box is
    // hitboxDimensions / 1.5 around worldPosition (Enemy::CheckPlayerCollision).
    struct EnemyView { float dx, dy, vx, vy, ex, ey; };
    std::vector<EnemyView> enemies;
    rank.clear();
    const int active = th08::g_EnemyManager.activeEnemyCount;
    for (int i = 0, seen = 0; i < 480 && seen < active; i++) {
        const th08::Enemy &e = th08::g_EnemyManager.enemies[i];
        if (!(e.flags1 & 1)) continue;
        seen++;
        if (!(e.flags1 & (1u << 2))) continue;  // no player collision
        const float ex = e.hitboxDimensions.x / 1.5f / 2 + hx, ey = e.hitboxDimensions.y / 1.5f / 2 + hy;
        const float dx = e.worldPosition.x - px, dy = e.worldPosition.y - py;
        enemies.push_back({dx, dy, e.lastFrameDisplacement.x, e.lastFrameDisplacement.y, ex, ey});
        rank.push_back({std::max(std::fabs(dx) - ex, std::fabs(dy) - ey), (int)enemies.size() - 1});
    }
    nearest(rank, OBS_ENEMIES);
    for (int j = 0; j < (int)rank.size(); j++) {
        const auto &e = enemies[rank[j].index];
        float *f = o + j * OBS_ENEMY_FEATURES;
        f[0] = clipf(e.dx / kPos, -kClip, kClip);
        f[1] = clipf(e.dy / kPos, -kClip, kClip);
        f[2] = clipf(e.vx / kSpeed, -4, 4);
        f[3] = clipf(e.vy / kSpeed, -4, 4);
        f[4] = e.ex / (2 * kExtent);
        f[5] = e.ey / (2 * kExtent);
    }
    o += OBS_ENEMIES * OBS_ENEMY_FEATURES;

    // ---- Items, nearest first (the manager's active list)
    struct ItemView { float dx, dy; bool power, collecting; };
    std::vector<ItemView> items;
    rank.clear();
    for (const th08::Item *it = th08::g_ItemManager.itemListHead.next; it; it = it->next) {
        const float dx = it->currentPosition.x - px, dy = it->currentPosition.y - py;
        const int type = it->itemType;
        items.push_back({dx, dy, type == 0 || type == 2 || type == 4, it->state == 1});
        rank.push_back({dx * dx + dy * dy, (int)items.size() - 1});
    }
    nearest(rank, OBS_ITEMS);
    for (int j = 0; j < (int)rank.size(); j++) {
        const auto &it = items[rank[j].index];
        float *f = o + j * OBS_ITEM_FEATURES;
        f[0] = clipf(it.dx / kPos, -kClip, kClip);
        f[1] = clipf(it.dy / kPos, -kClip, kClip);
        f[2] = it.power ? 1 : 0;
        f[3] = it.collecting ? 1 : 0;
    }
    o += OBS_ITEMS * OBS_ITEM_FEATURES;

    // ---- Clearance of each action: the player holds the action for up to
    // OBS_HORIZON frames (movement speeds and area as Player::Move), bullets
    // (fired or spawning) and collidable enemies move on. Per action: the
    // smallest hitbox gap within 8 frames and within the horizon, and how
    // soon the first contact comes.
    //
    // Bullets that turned and changed speed the same way over the last two
    // frames keep doing so (version 11; Stage 5's spell 108 curves its
    // bullets, and a straight-line forecast flipped between clear and
    // contact frame to frame). A bullet's previous position, velocity and
    // change are kept per pool slot from the previous call; they count only
    // if the bullet moved on from there by its velocity (the same bullet,
    // one frame later).
    struct Track { float x, y, vx, vy, ang, ds; std::uint64_t call, measured; };
    static std::vector<Track> tracks;
    static std::uint64_t calls = 0;
    calls++;
    struct Mover { float dx, dy, vx, vy, ex, ey, c, s, ds; };
    std::vector<Mover> movers;
    constexpr float kMaxPlayerSpeed = 6.0f;
    for (const auto &b : bullets) {
        float c = 1, sn = 0, ds = 0;
        if (b.slot >= 0) {
            if ((int)tracks.size() <= b.slot) tracks.resize(b.slot + 1, Track{0, 0, 0, 0, 0, 0, 0, 0});
            Track &tr = tracks[b.slot];
            float ang = 0, dsp = 0;
            std::uint64_t measured = 0;
            if (tr.call + 1 == calls && std::fabs(b.x - tr.x - b.vx) < 1.5f && std::fabs(b.y - tr.y - b.vy) < 1.5f) {
                const float s0 = std::hypot(tr.vx, tr.vy), s1 = std::hypot(b.vx, b.vy);
                if (s0 > 0.05f && s1 > 0.05f) {
                    ang = std::atan2(tr.vx * b.vy - tr.vy * b.vx, tr.vx * b.vx + tr.vy * b.vy);
                    dsp = s1 - s0;
                    measured = calls;
                    // Only a steady change (the same over the last two frames)
                    // is carried on: one-off turns are followed by straight flight.
                    if (tr.measured + 1 == calls && std::fabs(ang - tr.ang) < 0.02f && std::fabs(dsp - tr.ds) < 0.05f) {
                        const float a = clipf(ang, -0.15f, 0.15f);
                        c = std::cos(a);
                        sn = std::sin(a);
                        ds = clipf(dsp, -0.2f, 0.2f);
                    }
                }
            }
            tr = {b.x, b.y, b.vx, b.vy, ang, dsp, calls, measured};
        }
        if (b.state < 1 || b.state > 4) continue;
        const float dx = b.x - px, dy = b.y - py;
        const float ex = b.full_width / 2 + hx, ey = b.full_height / 2 + hy;
        const float gap = std::max(std::fabs(dx) - ex, std::fabs(dy) - ey);
        const float reach = (std::fabs(b.vx) + std::fabs(b.vy) + std::fabs(ds) * OBS_HORIZON + kMaxPlayerSpeed) *
                            OBS_HORIZON;
        if (gap < reach) movers.push_back({dx, dy, b.vx, b.vy, ex, ey, c, sn, ds});
    }
    for (const auto &e : enemies) {
        const float gap = std::max(std::fabs(e.dx) - e.ex, std::fabs(e.dy) - e.ey);
        if (gap < (std::fabs(e.vx) + std::fabs(e.vy) + kMaxPlayerSpeed) * OBS_HORIZON)
            movers.push_back({e.dx, e.dy, e.vx, e.vy, e.ex, e.ey, 1, 0, 0});
    }
    // Their positions relative to the player's current position, frame by frame.
    std::vector<float> traj(2 * movers.size() * OBS_HORIZON);
    for (size_t m = 0; m < movers.size(); m++) {
        const Mover &mv = movers[m];
        float x = mv.dx, y = mv.dy, vx = mv.vx, vy = mv.vy, sp = std::hypot(vx, vy);
        const bool curved = mv.s != 0 || mv.ds != 0;
        for (int t = 0; t < OBS_HORIZON; t++) {
            if (curved) {
                const float rx = vx * mv.c - vy * mv.s, ry = vx * mv.s + vy * mv.c;
                const float now = std::hypot(rx, ry);
                sp = std::max(0.0f, sp + mv.ds);
                vx = now > 1e-6f ? rx * sp / now : 0;
                vy = now > 1e-6f ? ry * sp / now : 0;
            }
            x += vx;
            y += vy;
            traj[2 * (m * OBS_HORIZON + t)] = x;
            traj[2 * (m * OBS_HORIZON + t) + 1] = y;
        }
    }
    // Lasers, in each laser's rotated frame as BulletManager / CalcLaserHitbox
    // test them: along the beam [start, end] (70% of it, centred, once the
    // tail has left the origin), across it half of width / 2; the end moves
    // at `speed`. Starting lasers become lethal at hitbox_start_time,
    // despawning ones stay lethal for hitbox_end_delay frames.
    //
    // Lasers that rotated and whose origin moved the same way over the last
    // two frames keep doing so (version 15; Lunatic Final A sweeps rotating
    // beams, which a fixed beam missed by ~1 px per frame at 170 px). The
    // session reports each laser's change over the last update per pool slot.
    struct Beam { float ox, oy, angle, dang, dox, doy, start, end, length, speed, half_v; int on, off; };
    struct LaserTrack { float dang, dox, doy; std::uint64_t call; };
    static std::vector<LaserTrack> laser_tracks;
    std::vector<Beam> beams;
    for (const auto &l : lasers) {
        float dang = 0, dox = 0, doy = 0;
        if (l.slot >= 0) {
            if ((int)laser_tracks.size() <= l.slot) laser_tracks.resize(l.slot + 1, LaserTrack{0, 0, 0, 0});
            LaserTrack &tr = laser_tracks[l.slot];
            if (l.motion_observed) {
                if (tr.call + 1 == calls && std::fabs(l.angle_delta - tr.dang) < 0.002f &&
                    std::fabs(l.origin_delta_x - tr.dox) < 0.05f && std::fabs(l.origin_delta_y - tr.doy) < 0.05f) {
                    dang = clipf(l.angle_delta, -0.05f, 0.05f);
                    dox = clipf(l.origin_delta_x, -8, 8);
                    doy = clipf(l.origin_delta_y, -8, 8);
                }
                tr = {l.angle_delta, l.origin_delta_x, l.origin_delta_y, calls};
            } else {
                tr.call = 0;
            }
        }
        int on = 0, off = OBS_HORIZON + 1;
        if (l.state == 0) on = std::max(0, std::min(l.hitbox_start_time, l.start_time) - l.timer);
        else if (l.state == 2) off = l.hitbox_end_delay - l.timer;
        else if (l.state != 1) continue;
        if (on > OBS_HORIZON || off <= 0) continue;
        beams.push_back({l.origin_x, l.origin_y, l.angle, dang, dox, doy, l.start_offset, l.end_offset,
                         l.start_length, l.state == 2 ? 0.0f : l.speed, l.width / 4, on, off});
    }
    // Each beam's origin and direction frame by frame.
    struct BeamAt { float ox, oy, c, s; };
    std::vector<BeamAt> beam_at(beams.size() * (OBS_HORIZON + 1));
    for (size_t k = 0; k < beams.size(); k++) {
        const Beam &b = beams[k];
        for (int t = 0; t <= OBS_HORIZON; t++) {
            const float a = b.angle + t * b.dang;
            beam_at[k * (OBS_HORIZON + 1) + t] = {b.ox + t * b.dox, b.oy + t * b.doy, std::cos(a), std::sin(a)};
        }
    }
    const th08::Player &pl = th08::g_Player;
    const float x0 = th08::g_GameManager.playerMovementTopLeftPos.x, y0 = th08::g_GameManager.playerMovementTopLeftPos.y;
    const float x1 = x0 + th08::g_GameManager.playerMovementAreaSize.x;
    const float y1 = y0 + th08::g_GameManager.playerMovementAreaSize.y;
    static const int dir_x[N_DIRECTIONS] = {0, 0, 0, -1, 1, -1, 1, -1, 1};
    static const int dir_y[N_DIRECTIONS] = {0, -1, 1, 0, 0, -1, -1, 1, 1};
    auto velocity = [&](int a, float *vx, float *vy) {
        *vx = *vy = 0;
        if (a < 0 || a >= N_ACTIONS) return;
        const bool focus = a >= N_DIRECTIONS;
        const th08::PlayerRawShtFile *sht = focus ? pl.secondaryShtFile : pl.primaryShtFile;
        const int d = a % N_DIRECTIONS;
        if (!sht || !d) return;
        const bool diag = dir_x[d] && dir_y[d];
        const float speed = focus ? (diag ? sht->focusedDiagonalSpeed : sht->focusedAxisSpeed)
                                  : (diag ? sht->normalDiagonalSpeed : sht->normalAxisSpeed);
        *vx = dir_x[d] * speed * pl.horizontalSpeedMultiplier;
        *vy = dir_y[d] * speed * pl.verticalSpeedMultiplier;
    };
    // Input acts one frame late: the next frame moves by the previous action
    // (version 13; the clearance used to apply the new action at once).
    float lvx, lvy;
    velocity(last_action, &lvx, &lvy);
    bool any_contact = false;
    for (int a = 0; a < N_ACTIONS; a++) {
        float *f = o + a * OBS_CLEARANCE_FEATURES;
        float vx, vy;
        velocity(a, &vx, &vy);
        float near_gap = 1e9f, far_gap = 1e9f;
        int contact = 0;
        float qx = px, qy = py;
        for (int t = 1; t <= OBS_HORIZON; t++) {
            qx = clipf(qx + (t == 1 ? lvx : vx), x0, x1);
            qy = clipf(qy + (t == 1 ? lvy : vy), y0, y1);
            const float ox = qx - px, oy = qy - py;  // player offset from now
            float g = 1e9f;
            for (size_t m = 0; m < movers.size(); m++) {
                const float *q = &traj[2 * (m * OBS_HORIZON + t - 1)];
                g = std::min(g, std::max(std::fabs(q[0] - ox) - movers[m].ex, std::fabs(q[1] - oy) - movers[m].ey));
            }
            for (size_t k = 0; k < beams.size(); k++) {
                const Beam &b = beams[k];
                if (t < b.on || t >= b.off) continue;
                const BeamAt &w = beam_at[k * (OBS_HORIZON + 1) + t];
                const float rx = qx - w.ox, ry = qy - w.oy;
                const float u = rx * w.c + ry * w.s, v = -rx * w.s + ry * w.c;
                const float end = b.end + t * b.speed;
                const float start = std::max(0.0f, std::max(b.start, end - b.length));
                const float mid = (start + end) / 2, half = (end - start) / 2 * (start > 0 ? 0.7f : 1.0f);
                g = std::min(g, std::max(std::fabs(u - mid) - half - hx, std::fabs(v) - b.half_v - hy));
            }
            if (t <= 8) near_gap = std::min(near_gap, g);
            far_gap = std::min(far_gap, g);
            if (g < 0 && !contact) contact = t;
        }
        f[0] = clipf(near_gap / 8.0f, -1, 4);
        f[1] = clipf(far_gap / 16.0f, -1, 4);
        f[2] = contact ? float(OBS_HORIZON + 1 - contact) / OBS_HORIZON : 0;
        any_contact = any_contact || contact;
    }
    o += N_ACTIONS * OBS_CLEARANCE_FEATURES;

    // ---- Escapes (version 14): take action a for OBS_ESCAPE_SWITCH decisions
    // (the first frame still moves by the previous action), then any action b
    // for the rest of the horizon; the fraction of b that never touch a hazard.
    // Only computed when some held action meets a hazard within the horizon.
    float *esc = o;
    if (!any_contact) {
        for (int a = 0; a < N_ACTIONS; a++) esc[a] = 1;
        return danger;
    }
    // Per frame, the movers the player can reach by then (speed <= kMaxPlayerSpeed).
    std::vector<std::vector<int>> near(OBS_HORIZON + 1);
    for (size_t m = 0; m < movers.size(); m++)
        for (int t = 1; t <= OBS_HORIZON; t++) {
            const float *q = &traj[2 * (m * OBS_HORIZON + t - 1)];
            if (std::max(std::fabs(q[0]) - movers[m].ex, std::fabs(q[1]) - movers[m].ey) < kMaxPlayerSpeed * t + 1)
                near[t].push_back(int(m));
        }
    auto hit = [&](int t, float qx, float qy) {
        const float ox = qx - px, oy = qy - py;
        for (int m : near[t]) {
            const float *q = &traj[2 * (m * OBS_HORIZON + t - 1)];
            if (std::fabs(q[0] - ox) < movers[m].ex && std::fabs(q[1] - oy) < movers[m].ey) return true;
        }
        for (size_t k = 0; k < beams.size(); k++) {
            const Beam &b = beams[k];
            if (t < b.on || t >= b.off) continue;
            const BeamAt &w = beam_at[k * (OBS_HORIZON + 1) + t];
            const float rx = qx - w.ox, ry = qy - w.oy;
            const float u = rx * w.c + ry * w.s, v = -rx * w.s + ry * w.c;
            const float end = b.end + t * b.speed;
            const float start = std::max(0.0f, std::max(b.start, end - b.length));
            const float mid = (start + end) / 2, half = (end - start) / 2 * (start > 0 ? 0.7f : 1.0f);
            if (std::fabs(u - mid) < half + hx && std::fabs(v) < b.half_v + hy) return true;
        }
        return false;
    };
    float avx[N_ACTIONS], avy[N_ACTIONS];
    for (int a = 0; a < N_ACTIONS; a++) velocity(a, &avx[a], &avy[a]);
    const int first = OBS_ESCAPE_SWITCH + 1;  // frames moved before b takes over (one frame of input delay)
    for (int a = 0; a < N_ACTIONS; a++) {
        float qx = px, qy = py;
        bool dead = false;
        for (int t = 1; t <= first && !dead; t++) {
            qx = clipf(qx + (t == 1 ? lvx : avx[a]), x0, x1);
            qy = clipf(qy + (t == 1 ? lvy : avy[a]), y0, y1);
            dead = hit(t, qx, qy);
        }
        int ok = 0;
        if (!dead)
            for (int b = 0; b < N_ACTIONS; b++) {
                float rx = qx, ry = qy;
                bool d = false;
                for (int t = first + 1; t <= OBS_HORIZON && !d; t++) {
                    rx = clipf(rx + avx[b], x0, x1);
                    ry = clipf(ry + avy[b], y0, y1);
                    d = hit(t, rx, ry);
                }
                ok += !d;
            }
        esc[a] = float(ok) / N_ACTIONS;
    }
    return danger;
}

}  // namespace th08rl
