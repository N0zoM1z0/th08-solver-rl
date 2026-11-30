# Experiments

Every training run has a config in `configs/`, a row in
[index.tsv](index.tsv) and, once it has ended, notes in
`experiments/<id>/notes.md`. Full outputs (checkpoints, logs, worker
directories) stay in `runs/<id>/`, which is not tracked; curated logs and
evaluation results are copied here.

Ids: `E` training runs, `V` evaluations of existing policies. A run keeps
its id even when it fails.

Evaluation seeds: training workers derive episode seeds from the run's
`[train] seed` (1 unless stated); evaluations use `--seed 1000` and up, so
their episodes differ from training.
