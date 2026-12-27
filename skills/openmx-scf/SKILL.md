---
name: openmx-scf
description: Diagnose OpenMX SCF convergence, extract residual histories by MD step, and investigate oscillation, stagnation or growth in CPU output.
---

# Diagnose an OpenMX calculation

Identify the release, input file and output belonging to the same run.
Use the target distribution as the authority for keywords and output.
The optional reader below comes from an unofficial OpenMX CPU fork.

## Establish what happened

1. For one standard output stream, use `python3 tools/openmx_scf.py run.std`
   from a checkout containing [the reader](../../tools/openmx_scf.py).
   It streams the file and emits one JSON record. Exit 0 means a normal
   finish with explicit convergence for every reported step. Exit 1 means
   incomplete, unknown or unconverged. Exit 2 indicates a read or format error.
2. On a distribution without the tool, locate the SCF outcome messages
   containing `The SCF was` and the final `normally finished` message.
   A step marked `not fully achieved` disqualifies a run as a converged
   reference, even if a later step converges. Check the expected step count
   against the input and account for restarts or early stopping. For a crash,
   start with the earliest error in standard error or the launcher log.
   Keep separate runs and restart segments distinct.
3. Compare the recorded criterion and residual at each affected MD step.
   A sample count depends on the output verbosity. In OpenMX 4.0,
   `DFT.c` prints the square root of the absolute stored residual norm.
   The stopping rule can also use the energy change and a stored norm.
   Check the solver branch in `DFT.c` before comparing the two printed
   numbers. Changing the mixing method may change the normalization.
   At `level.of.stdout 0`, a finished run may lack an explicit outcome.
   The reader reports this case as `unknown`.
4. Confirm the final energy against the corresponding `Utot.` in the
   system output. Check the force components and spin state before
   interpreting two close energies as equivalent results.

## Investigate a residual trend

Run `python3 tools/openmx_scf.py run.std --diagnose` for a short assessment
of each MD step. Add `--history` to retain the full sequence of printed
`NormRD` values. For long runs start with the diagnostics alone.

Read `steps` for explicit outcomes. In an interrupted run, `pending`
describes the last unfinished step. In a quiet run, earlier steps without
outcome messages appear in `unreported_steps` and the last one in
`pending`. Their convergence is unknown. A mismatch between a residual
and an explicit MD outcome calls for checking the original log.

The reader's `diagnostic_rules` give the window length and thresholds.
Each `diagnosis` contains the actual window, rising transitions, direction
reversals and a suggested check. Interpret the patterns as clues.

- `stagnation` means the range is small relative to the largest sample.
- `divergence` requires both repeated increases and substantial growth
  from the first to the last sample.
- `oscillation` requires repeated reversals and a persistent peak,
  comparing the last pair with the first pair.

Short windows and printed zeros limit interpretation. A transient increase
can be normal during Pulay mixing. Keep the explicit outcome separate
from the trend, and compare the energy changes at the same steps.
Consult the [SCF manual](https://www.openmx-square.org/openmx_man4.0/s16_1_scf-convergence-overview.html)
for the mixed quantity and the [live update procedure](https://www.openmx-square.org/openmx_man4.0/s16_3_otf-scf.html)
when a setting may have changed during the run.

## Choose a discriminating follow-up

- For a two-cycle, compare alternating residuals and electronic energies.
  Test a smaller mixing weight with the same initialization.
- For a sharp rise at the Pulay transition, align the iteration with
  `scf.Mixing.StartPulay` and inspect the available history. Try a shorter
  history in a separate run. Isolate repeated or singular residuals.
- For a residual plateau, check reproducibility at fixed settings first.
  Then vary a single numerical parameter, such as k-point sampling.
  Report the resulting change in the observable as well as the residual.
- For a restarted run, verify the input, database and restart provenance
  and look for live SCF keyword updates. Preserve the original files.

Report which evidence supports each diagnosis. A change in temperature,
occupation or magnetic initialization can select another physical state.
Record such changes explicitly.

See [an unconverged Kerker calculation](../../docs/workflow-checks.md#an-unconverged-run-that-finished-normally)
for a worked example.
