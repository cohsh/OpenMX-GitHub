---
name: openmx-scf
description: Diagnose OpenMX SCF convergence, extract residual histories by MD step, and investigate oscillation, stagnation or growth in CPU output.
---

# Diagnose an OpenMX calculation

Identify the release, input file and output belonging to the same run.
Use the target distribution as the authority for keywords and output.
The optional reader below comes from an unofficial OpenMX CPU fork.

## Establish what happened

Run `python3 tools/openmx_scf.py run.std --diagnose` on one standard
output stream. The [reader](../../tools/openmx_scf.py) writes JSON.
Read `status` first. Without the reader, check every `The SCF was`
message and the final termination message in the original output.

| Status | Interpretation and next check |
| --- | --- |
| `converged` | Normal finish with explicit convergence at every reported step. Check the expected step count, restarts and any early stop. |
| `unconverged` | Inspect the first entry in `steps` with `converged: false`. A later success cannot validate that step. |
| `incomplete` | Inspect `pending` if present. Start with the earliest error in stderr or the launcher log. |
| `unknown` | The run finished without explicit SCF outcomes. Check output verbosity and `unreported_steps`. Recover the evidence or rerun with more output. |

Only `converged` returns exit 0. The other statuses return 1. Exit 2
indicates a read or format error. Check for concatenated runs. Verify
the final energy, forces and magnetic state with the
[results reader](../openmx-validation/SKILL.md#check-fixed-structure-runs).

## Investigate a residual trend

Read each step's `diagnosis` alongside its outcome. The JSON includes
the recent `NormRD` samples, trend and suggested check. Consult
`diagnostic_rules` for the thresholds. Add `--history` only when the
full sequence is needed. Short windows and printed zeros limit inference.

In OpenMX 4.0, [DFT.c](../../openmx4.0/source/DFT.c) prints the square root
of the absolute stored residual norm. The stopping rule can also use
the energy change and a stored norm. Check the active solver and mixing
method before comparing the printed residual with the criterion. A
transient rise during Pulay mixing alone cannot establish divergence.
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
