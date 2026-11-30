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
    clear_as_survival: bool = True  # the final clear is worth surviving forever: alive*frames/(1-gamma)


def interval_reward(recs: np.ndarray, w: RewardWeights) -> np.ndarray:
    return (w.alive * recs["frames"].astype(np.float32) + w.miss * recs["miss"] + w.clear * recs["cleared"]
            + w.graze * recs["graze"] + w.damage * recs["damage"])


@dataclass
class Batch:
    obs: np.ndarray
    actions: np.ndarray
    logp: np.ndarray
    advantages: np.ndarray
    returns: np.ndarray
    values: np.ndarray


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
        n = len(recs)
        adv = np.zeros(n, np.float32)
        for i in range(n - 2, -1, -1):
            if not is_dec[i]:
                continue
            j = i + 1
            r = rewards[j]
            if recs["done"][j]:
                outcome = recs["outcome"][j]
                if outcome == P.OUTCOME_TIMEOUT:
                    v_next = values[j]
                elif outcome == P.OUTCOME_CLEAR and w.clear_as_survival:
                    v_next = 0.0
                    r = r + survival_value
                else:
                    v_next = 0.0
                cont = 0.0
            else:
                v_next = values[j]
                cont = 1.0 if is_dec[j] else 0.0
            if w.danger_shaping:
                terminal = recs["done"][j] and recs["outcome"][j] != P.OUTCOME_TIMEOUT
                r = r + w.danger_shaping * (recs["danger"][i] - (0.0 if terminal else gamma * recs["danger"][j]))
            delta = r + gamma * v_next - values[i]
            adv[i] = delta + gamma * lam * cont * (adv[j] if is_dec[j] else 0.0)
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
    lr: float = 3e-4
    epochs: int = 4
    minibatch: int = 4096
    clip: float = 0.2
    value_coef: float = 0.5
    entropy_coef: float = 0.01
    max_grad_norm: float = 0.5
    target_kl: float = 0.03


def ppo_update(model, opt, batch: Batch, cfg: PPOConfig, rng: np.random.Generator) -> dict:
    obs = torch.from_numpy(batch.obs)
    act = torch.from_numpy(batch.actions)
    old_logp = torch.from_numpy(batch.logp)
    adv = torch.from_numpy(batch.advantages)
    adv = (adv - adv.mean()) / (adv.std() + 1e-8)
    ret = torch.from_numpy(batch.returns)
    n = len(act)
    stats = {"policy_loss": 0.0, "value_loss": 0.0, "entropy": 0.0, "approx_kl": 0.0, "clipfrac": 0.0}
    count = 0
    stop = False
    for _ in range(cfg.epochs):
        perm = rng.permutation(n)
        for start in range(0, n, cfg.minibatch):
            mb = torch.from_numpy(perm[start:start + cfg.minibatch])
            logits, value = model(obs[mb])
            dist = torch.distributions.Categorical(logits=logits)
            logp = dist.log_prob(act[mb])
            ratio = torch.exp(logp - old_logp[mb])
            a = adv[mb]
            pl = -torch.min(ratio * a, torch.clamp(ratio, 1 - cfg.clip, 1 + cfg.clip) * a).mean()
            vl = 0.5 * ((value - ret[mb]) ** 2).mean()
            ent = dist.entropy().mean()
            loss = pl + cfg.value_coef * vl - cfg.entropy_coef * ent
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
