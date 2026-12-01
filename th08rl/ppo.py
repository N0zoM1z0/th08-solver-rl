"""Transitions from record streams, GAE, and the PPO update."""
from dataclasses import dataclass

import numpy as np
import torch

from . import protocol as P


@dataclass
class RewardWeights:
    alive: float = 0.01     # per game frame survived
    miss: float = -5.0      # the player was hit (the episode ends)
    clear: float = 0.0      # per stage cleared; the final clear also adds the survival value below
    graze: float = 0.0      # per graze point
    damage: float = 0.0     # per point of boss life taken
    # Potential-based shaping with potential -danger (env/obs.hpp): adds
    # danger_shaping * (danger(s) - gamma * danger(s')) to every transition,
    # with danger 0 after a terminal one. It leaves optimal policies unchanged.
    danger_shaping: float = 0.0
    # The same shaping with potential -wall (side-wall proximity, env/obs.hpp).
    wall_shaping: float = 0.0
    # Per unit of power gained (observation entry 4 is power / 128). In
    # complete runs Stage 2 began with ~30-40 of 128 power while practice
    # mode, where the members trained, gives 112.
    power: float = 0.0
    # Per decision whose action, held, would touch a hazard within
    # contact_frames frames by the observation's clearance (protocol 9+)
    # while another action stays clear for the whole horizon. Policies
    # ignored the clearance away from the positions they trained at (E027:
    # Final A, high on the screen).
    contact: float = 0.0
    contact_frames: int = 8
    # The alternative must stay clear for this many frames; beyond the
    # horizon (default): no contact in it. Dense cards rarely have such an
    # action (E028, Final A's spell 119), so a shorter one gives them a signal.
    contact_clear_for: int = P.OBS_HORIZON + 1
    clear_as_survival: bool = True  # the final clear is worth surviving forever: alive*frames/(1-gamma)


def interval_reward(recs: np.ndarray, w: RewardWeights) -> np.ndarray:
    f = lambda k: recs[k].astype(np.float32)
    return (w.alive * f("frames") + w.miss * f("miss") + w.clear * f("cleared") + w.graze * f("graze")
            + w.damage * f("damage"))


@dataclass
class Batch:
    obs: np.ndarray
    actions: np.ndarray
    logp: np.ndarray
    advantages: np.ndarray
    returns: np.ndarray
    values: np.ndarray


def contact_mask(recs, frames: int, clear_for: int = P.OBS_HORIZON + 1) -> np.ndarray:
    """Decisions whose action, held, touches a hazard within `frames` frames
    by the observation's clearance while another action stays clear for at
    least `clear_for` frames (beyond the horizon: no contact in it)."""
    n = len(recs)
    c = recs["obs"][:, P.OBS_CLEARANCE_OFFSET:P.OBS_ESCAPE_OFFSET]
    c = c.reshape(n, P.N_ACTIONS, P.OBS_CLEARANCE_FEATURES)[:, :, 2]
    chosen = c[np.arange(n), np.clip(recs["action"], 0, P.N_ACTIONS - 1)]
    # Feature 2 is (H + 1 - t) / H for a first contact at frame t, 0 for none.
    eps = 1e-4
    imminent = chosen >= (P.OBS_HORIZON + 1 - frames) / P.OBS_HORIZON - eps
    if clear_for > P.OBS_HORIZON:
        alternative = c.min(axis=1) == 0
    else:
        alternative = c.min(axis=1) < (P.OBS_HORIZON + 1 - clear_for) / P.OBS_HORIZON - eps
    return (recs["action"] >= 0) & imminent & alternative


def build_batch(streams, model, w: RewardWeights, gamma: float, lam: float, decision_frames: int) -> Batch:
    """streams: one record array per worker. Decision i is followed by record
    i+1, which carries its reward: another decision, an episode end, or the
    collect's pending record (bootstrap)."""
    obs_l, act_l, logp_l, adv_l, ret_l, val_l = [], [], [], [], [], []
    survival_value = w.alive * decision_frames / (1 - gamma)
    for recs in streams:
        if len(recs) == 0:
            continue
        with torch.no_grad():
            values = model.value(torch.from_numpy(np.ascontiguousarray(recs["obs"]))).numpy()
        rewards = interval_reward(recs, w)
        is_dec = recs["action"] >= 0
        done = recs["done"].astype(bool)
        outcome = recs["outcome"]
        n = len(recs)
        # Transition i -> i+1 for every decision i (the last record is never one).
        nxt_done, nxt_out = done[1:], outcome[1:]
        bootstrap = ~nxt_done | (nxt_out == P.OUTCOME_TIMEOUT)
        r = rewards[1:].astype(np.float64)
        if w.clear_as_survival:
            r = r + survival_value * (nxt_done & (nxt_out == P.OUTCOME_CLEAR))
        if w.danger_shaping:
            danger = recs["danger"].astype(np.float64)
            r = r + w.danger_shaping * (danger[:-1] - gamma * bootstrap * danger[1:])
        if w.wall_shaping:
            wall = recs["wall"].astype(np.float64)
            r = r + w.wall_shaping * (wall[:-1] - gamma * bootstrap * wall[1:])
        if w.power:
            p = recs["obs"][:, 4].astype(np.float64)
            r = r + w.power * np.maximum(p[1:] - p[:-1], 0) * (recs["outcome"][1:] != P.OUTCOME_ERROR)
        if w.contact:
            r = r + w.contact * contact_mask(recs, w.contact_frames, w.contact_clear_for)[:-1]
        delta = r + gamma * bootstrap * values[1:] - values[:-1]
        cont = (~nxt_done & is_dec[1:]).astype(np.float64)
        delta, cont = delta.tolist(), cont.tolist()
        adv = np.zeros(n, np.float32)
        a = 0.0
        for i in range(n - 2, -1, -1):
            a = delta[i] + gamma * lam * cont[i] * a
            adv[i] = a
        idx = np.nonzero(is_dec[:-1])[0]
        obs_l.append(recs["obs"][idx])
        act_l.append(recs["action"][idx])
        logp_l.append(recs["logp"][idx])
        adv_l.append(adv[idx])
        ret_l.append(adv[idx] + values[idx])
        val_l.append(values[idx])
    cat = np.concatenate
    return Batch(cat(obs_l), cat(act_l).astype(np.int64), cat(logp_l), cat(adv_l), cat(ret_l), cat(val_l))


@dataclass
class PPOConfig:
    shield: int = 0  # set from [env] shield: the update masks logits as the workers did
    anti_trap: bool = False  # set from [env] anti_trap
    shield_margin: float = 0.0  # set from [env] shield_margin
    lr: float = 3e-4
    epochs: int = 4
    minibatch: int = 4096
    clip: float = 0.2
    value_coef: float = 0.5
    entropy_coef: float = 0.01
    max_grad_norm: float = 0.5
    target_kl: float = 0.03


def shield_mask(obs: torch.Tensor, frames: int, anti_trap: bool = False, margin: float = 0.0) -> torch.Tensor:
    """The actions env/obs.cpp apply_shield rules out: first contact within
    `frames` frames by the clearance while some action has none that soon;
    with anti_trap, then those without escapes when a remaining one has some."""
    c = obs[:, P.OBS_CLEARANCE_OFFSET:P.OBS_ESCAPE_OFFSET]
    c = c.reshape(-1, P.N_ACTIONS, P.OBS_CLEARANCE_FEATURES)[:, :, 2]
    limit = torch.tensor(float(P.OBS_HORIZON + 1 - frames) / P.OBS_HORIZON, dtype=torch.float32) - \
        torch.tensor(1e-4, dtype=torch.float32)
    contact = c >= limit
    open_ = ~contact | contact.all(dim=1, keepdim=True)
    if anti_trap:
        has_esc = obs[:, P.OBS_ESCAPE_OFFSET:P.OBS_ESCAPE_OFFSET + P.N_ACTIONS] > 1e-6
        any_esc = (open_ & has_esc).any(dim=1, keepdim=True)
        open_ = open_ & (has_esc | ~any_esc)
    if margin > 0:
        near = obs[:, P.OBS_CLEARANCE_OFFSET:P.OBS_ESCAPE_OFFSET].reshape(-1, P.N_ACTIONS, P.OBS_CLEARANCE_FEATURES)[:, :, 0]
        wide = near >= torch.tensor(margin / 8, dtype=torch.float32)
        any_wide = (open_ & wide).any(dim=1, keepdim=True)
        open_ = open_ & (wide | ~any_wide)
    return ~open_


def ppo_update(model, opt, batch: Batch, cfg: PPOConfig, rng: np.random.Generator, demos=None,
               demo_coef: float = 0.0) -> dict:
    """demos: optional (obs, actions) tensors; every minibatch then adds
    demo_coef times the cross-entropy of the actor on as many demonstration
    samples (an auxiliary imitation loss, as in DAPG)."""
    obs = torch.from_numpy(batch.obs)
    act = torch.from_numpy(batch.actions)
    old_logp = torch.from_numpy(batch.logp)
    adv = torch.from_numpy(batch.advantages)
    adv = (adv - adv.mean()) / (adv.std() + 1e-8)
    ret = torch.from_numpy(batch.returns)
    n = len(act)
    stats = {"policy_loss": 0.0, "value_loss": 0.0, "entropy": 0.0, "approx_kl": 0.0, "clipfrac": 0.0,
             "demo_loss": 0.0}
    count = 0
    stop = False
    for _ in range(cfg.epochs):
        perm = rng.permutation(n)
        for start in range(0, n, cfg.minibatch):
            mb = torch.from_numpy(perm[start:start + cfg.minibatch])
            logits, value = model(obs[mb])
            if cfg.shield:
                logits = logits.masked_fill(shield_mask(obs[mb], cfg.shield, cfg.anti_trap, cfg.shield_margin), -1e9)
            dist = torch.distributions.Categorical(logits=logits)
            logp = dist.log_prob(act[mb])
            ratio = torch.exp(logp - old_logp[mb])
            a = adv[mb]
            pl = -torch.min(ratio * a, torch.clamp(ratio, 1 - cfg.clip, 1 + cfg.clip) * a).mean()
            vl = 0.5 * ((value - ret[mb]) ** 2).mean()
            ent = dist.entropy().mean()
            loss = pl + cfg.value_coef * vl - cfg.entropy_coef * ent
            if demos is not None and demo_coef:
                di = torch.from_numpy(rng.integers(0, len(demos[1]), len(mb)))
                dl = torch.nn.functional.cross_entropy(model.pi(demos[0][di]), demos[1][di])
                loss = loss + demo_coef * dl
                stats["demo_loss"] += dl.item()
            opt.zero_grad()
            loss.backward()
            torch.nn.utils.clip_grad_norm_(model.parameters(), cfg.max_grad_norm)
            opt.step()
            with torch.no_grad():
                kl = ((ratio - 1) - torch.log(ratio)).mean().item()
                stats["policy_loss"] += pl.item()
                stats["value_loss"] += vl.item()
                stats["entropy"] += ent.item()
                stats["approx_kl"] += kl
                stats["clipfrac"] += ((ratio - 1).abs() > cfg.clip).float().mean().item()
                count += 1
            if cfg.target_kl and kl > 1.5 * cfg.target_kl:
                stop = True
                break
        if stop:
            break
    return {k: v / max(count, 1) for k, v in stats.items()} | {"updates": count}
