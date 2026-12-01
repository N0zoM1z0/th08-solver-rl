# E047: Final A with a wider network (512 units)

Config: [configs/e047_easy_final_a_wide.toml](../../configs/e047_easy_final_a_wide.toml).
E044's setting with the hidden layers widened from 256 to 512 units
(`ActorCritic.load_expanding` now widens: the new units start with zero
outgoing weights, so the widened network plays exactly like E044 iteration
75 at first; checked on random inputs and in th08_play). Stopped at
iteration 128 (7.9M decisions).

Sampled fresh clears per 20 iterations: 2/33, 2/36, 11/40, 11/33, 7/41,
9/35. At T 0.5 from the stage start (seeds 900-1019): iteration 50 23/120,
75 21/120, 100 18/120, 125 15/120; iteration 75 at T 0.7 22/120, at T 1.0
14/120. E044 iteration 75: 25/120 at T 0.5, 17/120 at T 1.0, 19/120 at
T 0.3. The wider network did not play better.

The sampled numbers overstate: through the worker in steady state with
iteration 75's weights fixed (warm-up of 20 collects dropped), fresh
episodes cleared 15/89 (17%) at T 1, against ~25% in the log over
iterations 41-120 (38/149). Collecting only a few collects is biased the
other way (short, missed episodes end first: 11/90).

Temperature 0.3 did not help the other members either (120 seeds): 4A
ensemble 70/120 (T 0.5: 71/120), Stage 5 E042 it50 61/120 (61/120).
