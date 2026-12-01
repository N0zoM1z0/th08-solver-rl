# E028: later stages with the contact penalty

Config: [configs/e028_easy_late_contact.toml](../../configs/e028_easy_late_contact.toml).
E027 plus a penalty of 0.1 per decision whose action, held, touches a hazard
within 8 frames by the clearance while another action is clear for the
whole 24-frame horizon; warm start E027 iteration 75. Stopped at iteration
77 (4.7M decisions). The penalty fired on ~0.9-1.0% of decisions.

- No clears. Mean frames per 20 iterations: 4A 11,276 / 12,447 / 11,717
  (E027's last block: 8,150); Stage 5 8,830 / 8,729 / 9,184 (4,738);
  Final A 3,979 / 4,256 / 4,633 (2,587).
- Final A at iteration 66 (12 seeds, T 0.5): the frame-300 misses are gone;
  8 of 12 missed in spell 119 (frames 4,600-5,500, 430-840 bullets), where
  hardly any action stays clear for 24 frames, so the penalty never fired.
  E029 lets the alternative need only 16 clear frames.
