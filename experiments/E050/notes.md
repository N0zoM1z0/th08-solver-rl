# E050: Final A trained with the shield in the loop

Config: [configs/e050_easy_final_a_shield.toml](../../configs/e050_easy_final_a_shield.toml).
E044 iteration 75 trained with shield 3 in the workers and in the PPO
update, learning rate 1e-4. Stopped at iteration 79 (4.9M decisions).

Sampled fresh clears (shielded, T 1): 10/33, 17/42, 8/36.

Held-out seeds 1100-1219, T 0.5, shield 3, observation version 12: E044
it75 45/120 (53/120 on the seeds 900-1019 where K = 3 was chosen: the
choice was a little optimistic there), E050 it25 36/120, it50 43/120, it75
49/120.

Under the shield the remaining Final A misses (12 traced seeds, 6 of 7 in
spell 143) came after actions the clearance called clear by 1-5 px: the
forecast moved the player by the new action at once, while the game moves
it by the previous one for a frame. Observation version 13 models that;
with it (same seeds 1100-1219, shield 3): E044 it75 84/120, E050 it75
94/120.
