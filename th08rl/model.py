"""Actor-critic network and its export to the worker format (env/policy.hpp).

Actor and critic are separate MLPs over the same observation. Only the actor
is exported: workers sample actions, the trainer evaluates values."""
import struct
from pathlib import Path

import numpy as np
import torch
from torch import nn

POLICY_MAGIC = 0x50383054
POLICY_FORMAT = 1


def mlp(inp: int, hidden: int, layers: int, out: int, out_gain: float) -> nn.Sequential:
    mods = []
    for i in range(layers):
        lin = nn.Linear(inp if i == 0 else hidden, hidden)
        nn.init.orthogonal_(lin.weight, gain=np.sqrt(2))
        nn.init.zeros_(lin.bias)
        mods += [lin, nn.ReLU()]
    head = nn.Linear(hidden, out)
    nn.init.orthogonal_(head.weight, gain=out_gain)
    nn.init.zeros_(head.bias)
    mods.append(head)
    return nn.Sequential(*mods)


class ActorCritic(nn.Module):
    def __init__(self, obs_dim: int, n_actions: int, hidden: int = 256, layers: int = 2):
        super().__init__()
        self.shape = dict(obs_dim=obs_dim, n_actions=n_actions, hidden=hidden, layers=layers)
        self.pi = mlp(obs_dim, hidden, layers, n_actions, 0.01)
        self.v = mlp(obs_dim, hidden, layers, 1, 1.0)

    def forward(self, obs: torch.Tensor):
        return self.pi(obs), self.v(obs).squeeze(-1)

    def value(self, obs: torch.Tensor) -> torch.Tensor:
        return self.v(obs).squeeze(-1)

    @torch.no_grad()
    def load_expanding(self, state: dict) -> bool:
        """Loads a state dict whose observation is a prefix of this model's
        (newer protocol versions only append entries). New inputs start with
        zero weights, so the expanded network computes what the old one did.
        Returns True when the input was expanded."""
        own = self.state_dict()
        expanded = False
        for k, v in state.items():
            if own[k].shape == v.shape:
                own[k].copy_(v)
            elif k.endswith("0.weight") and own[k].shape[0] == v.shape[0] and own[k].shape[1] > v.shape[1]:
                own[k].zero_()
                own[k][:, :v.shape[1]].copy_(v)
                expanded = True
            else:
                raise ValueError(f"incompatible parameter {k}: {tuple(v.shape)} vs {tuple(own[k].shape)}")
        return expanded

    @torch.no_grad()
    def export(self, path: Path, version: int):
        """Writes the actor in the worker format, atomically."""
        s = self.shape
        blob = [struct.pack("<8I", POLICY_MAGIC, POLICY_FORMAT, version, s["obs_dim"], s["n_actions"], s["layers"],
                            s["hidden"], 0)]
        for m in self.pi:
            if isinstance(m, nn.Linear):
                # torch stores [out][in]; the worker reads input-major [in][out].
                blob.append(m.weight.detach().t().contiguous().numpy().astype("<f4").tobytes())
                blob.append(m.bias.detach().numpy().astype("<f4").tobytes())
        tmp = Path(str(path) + ".tmp")
        tmp.write_bytes(b"".join(blob))
        tmp.replace(path)
