# Reading OpenMX workflow reports

These examples distinguish the electronic solver outcome, numerical
resolution and repeatability. They use the [CPU comparison environment](cpu-comparison.md#reproduction-conditions).
Keep all input files, numerical libraries and launch settings with the
measurements. The observed values are examples for this fork.

## An unconverged run that finished normally

Use the 100-step Kerker case in the [mixing comparison](cpu-comparison.md#mixing-variants).
Run `python3 tools/openmx_scf.py run.std --diagnose`. In the candidate
output, the process finished normally but OpenMX reported an unconverged
SCF step. The last six printed residuals decreased from 1.7098773e-5 to
1.7025770e-5. The tool returned exit 1 with `unconverged` and described
the slow decrease as `stagnation`. The trend alone would not establish
the cause. Check the initial density and mixing method before changing
the physical model.

## Electronic convergence at three different k meshes

Use the executable from `44fe3b8`, one MPI rank and four OpenMP threads.
The following POSIX shell example assumes a direct single-rank launch,
the default database location and an executable at the indicated path.
Start at the root of a checkout containing the Python tools.

```sh
set -e
exe="$PWD/openmx4.0/source/openmx"
python3 tools/openmx_convergence.py plan openmx4.0/work/Cdia.dat study \
  --data openmx4.0/DFT_DATA19 --kgrid '3 3 3' '5 5 5' '7 7 7'
for directory in study/case-*
do
    (cd "$directory" && "$exe" input.dat -nt 4 > run.std)
done
python3 tools/openmx_convergence.py compare study \
  --energy-tol 1e-4 --force-tol 1e-5
```

All three calculations reported SCF convergence on a 15 × 15 × 15
real-space grid. The final case was the comparison reference.

| SCF mesh | Total energy (Ha) | Absolute energy difference (Ha) | Largest force component difference (Ha/Bohr) |
| --- | ---: | ---: | ---: |
| 3 × 3 × 3 | −11.644077297936 | 0.02179416 | 4.745e-6 |
| 5 × 5 × 5 | −11.664677189389 | 0.00119427 | 6.613e-7 |
| 7 × 7 × 7 | −11.665871459076 | 0 | 0 |

The final command correctly returned `outside_tolerance` and exit 1.
Both coarser meshes met the illustrative force tolerance. Neither met
the energy tolerance. Refine the reference before deciding whether
7 × 7 × 7 itself is sufficient. Also check the cutoff and basis and
verify the observable relevant to the physical question.

## Timing pairs with conflicting results

Two pairs of direct Methane.dat runs compared `e2fe630` and `44fe3b8`
on one rank with two OpenMP threads. The second pair ran in reverse
order. All four runs took fourteen SCF iterations. The printed final
energy and forces agreed.

| Pair | Baseline wall time (s) | Candidate wall time (s) |
| --- | ---: | ---: |
| 1 | 31.538 | 10.581 |
| 2 | 4.651 | 10.247 |

Use the [performance workflow](../skills/openmx-performance/SKILL.md)
with `--pair base1 new1 --pair base2 new2 --top 3`. Both the wall
clock and internal elapsed time appeared in `timing_order_reversals`.
The ratio of median wall times would obscure the reversal. Investigate
startup, output and machine load before drawing a performance conclusion.
