# Third-party code

Circuit models for the vintage filter module (`src/plugin/VintageFilter`).
Copied as they are, except where noted. Licenses are in each folder.

| Folder | From | Commit | License | Used for |
|---|---|---|---|---|
| `jc303/` | https://github.com/midilab/jc303, `src/dsp/open303/` (David Lowenfels; rosic files by Robin Schmidt) | 93bf58f | `dfl_*`: AGPL-3.0-or-later; `rosic_*`, `Global*`: MIT | TB-303 diode ladder, EDP Wasp, Korg MS-20 |
| `jc303/math_approx/` | https://github.com/Chowdhury-DSP/math_approx | e1614a4 | BSD-3-Clause | used by the diode ladder |
| `mz101/` | https://github.com/simozzer/Mz101, `Source/SH101/` (Simon Moscrop) | 2855d4b | AGPL-3.0 | SH-101 (IR3109). Changed: `Vcf.h` keeps the stage taps and adds `highpass()` |
| `moogladders/` | https://github.com/ddiakopoulos/MoogLadders, `src/` (Dimitri Diakopoulos) | a968ec6 | Unlicense | Moog transistor ladder (HyperionMoog) |

The research behind this choice (accuracy, stability, CPU, licenses) was done
in December 2026; the short version is in `docs/opu-model.md`'s neighbour
`PLAN.md` under "Vintage filter".
