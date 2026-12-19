# Aculele — decision log

Directions chosen by ear, recorded per the A–Z listening-test convention in
the repository's `CLAUDE.md`, and the owner's product decisions. A choice made
by ear is recorded as made by ear, never written up as though a measurement
had settled it; an entry settled by a measurement says so and quotes it.

## 2026-12-19 — the tension bloom: candidate C chosen by the standing rule, then shipped off because it is not passive, 1.0.1 (owner's ear verdict pending)

**What was decided.** Whether Mechanism E, the string's tension bloom (`PerformanceRealism::twoWayTensionBloom`), ships, and in which form. The owner chose candidate B (mechanisms D + E + F) by ear after 1.0.0, as commit `5564789` records; that choice has no entry of its own here. A release audit then measured that 1.0.0's E adds energy to the string: with the bridge decoupled, a G4 on the Tenor's fluorocarbon string, Pick, velocity 127, rose 0.13-0.30 dB within a 25 ms window at 44.1-96 kHz, where without the bloom it falls at least 0.21 dB in every window (`Aculele.TensionBloomPassivity`).

**Letters.** Set `set-2026-12-19-tension-bloom`, kept outside the checkout with its `key.md`, not committed; level-matched on whole-file RMS to A:

- **A**: 1.0.0 as shipped (`f2b8777`): E as a resonator tuned to twice the fundamental, driven by the bridge slope; it answers a quarter-cycle late and pumps the string.
- **B**: 1.0.1 as it ships: E off.
- **C**: 1.0.1 with E on: the string's Kirchhoff-Carrier tension at each instant, applied to the loop's length in phase.

**Choice.** On 2026-12-19 the coordinator of the release pass chose **C** under the standing rule that a listening test's candidate wins over the baseline unless the owner says otherwise. The owner has not listened to this set; the owner's ear verdict is pending.

**What the measurements then decided.** C was implemented in the engine and measured before it shipped. It is not passive either: decoupled, a G4 on the Concert's or the Soprano's fluorocarbon string, Pick, velocity 127, rises 0.4-3.6 dB within a 25 ms window at 44.1-96 kHz, and on the Soprano Thumb preset, Pick, the loudest chords grow until the loop's bound and read +3.1 VU, which fails `Aculele.Levels` (the limit is -1 VU). A third form, the saddle's retarded stretch in place of the mean, grew a Soprano Thumb G4 at 44.1 kHz without bound. So E ships **off**, and 1.0.1 sounds as **B**. This part is settled by those measurements, not by ear. The C code remains, switched off, for a later passive form.

**What it licensed.** The default is D + F. The levels pinned for candidate B were kept: with E off every preset reads within 0.2 dB of -9 VU and `Aculele.Levels` passes. Against A, the seven demos change by -0.24 to +0.25 dB in level and lose 0.17-1.57 dB of their 1.5-6 kHz power against their 0.15-1.5 kHz power; the Tenor G4 loses 7.4 dB of it over its first 0.35 s. If the owner prefers A or C by ear, neither can ship as it stands: each adds energy to the string.

## 2026-12-08 — pick bending compliance and double-precision waveguide filters, 0.4.74 (A/B/C set; adopted under the owner's standing rule, shipped subset not yet heard)

**What was decided.** Whether to ship physical-modeling refinements ported from Acustra and Aculyre on top of `0.4.73`. Candidate **C** in the A/B/C listening set originally combined four changes (`PickBendingProfile`, `PolarizationRotation`, `FingerContact`, and `double`-precision waveguide filters). Following `CLAUDE.md`'s constant-sourcing limit (arbitrary or unmeasured constants do not ship), `PolarizationRotation` (`0.0018 * saddleLeverArm`) and `FingerContact` (unmeasured `2.15` / `0.056` / `0.010` hold durations) were withheld, and only the physics-derived, zero-arbitrary-constant changes ship in `0.4.74`:

1. **`PickBendingProfile`** (`Source/DSP/PickBendingProfile.h`, from Acustra): adds the screened Green bending compliance correction $(1 - w^2\,d^2/d\phi^2)^{-1}$ with $w = \sqrt{B}\cdot\text{frameScale}/(2\pi)$ using `voice.dispersionDesignInharmonicity` in `writePickRelease` / `applyPickBendingCompliance` whenever `pick && modes == 1` (i.e., `PickingTechnique::Pick` and fingernail strokes — Finger nails, Strum downstrokes, and Thumb upstrokes — on non-harmonic plucks), rounding the stiff string's release kink without changing release velocity or total static saddle reaction while preserving `releaseOverPeriod` / `warmSections`.
2. **`double`-precision waveguide filters** (`Source/DSP/AculeleEngine.h`, `Source/DSP/AculeleEngine.cpp`, and `Tests/DispersionStateTests.cpp`): upgrades `StringLoop` loss shelves (`OnePoleState<double>` / `StringLossShelf`), dispersion allpasses (`SecondOrderAllpass<double>`), Thiran fractional-delay read (`readDelay`, `allpassY1`/`allpassY2`), `releaseOverPeriod` Thiran warming, and bending/constant-loss biquad states to `double` precision, with `Double2` SIMD in `StringLoop::advancePair`.

**Letters and protocol note.** The earlier A/B/C listening set did **not** follow `CLAUDE.md`'s single-change / A-is-shipping convention: **A** (`0799426`) was the pre-`ProtocodusDSP` baseline, **B** (`3b1a29e`, `0.4.73`) was the actual shipping engine (`A - B` null `-116.11 dBFS`), and **C** combined all four changes above on *Tenor Fluorocarbon Fingerstyle* (`factoryPresets[2]`) alone. Rendered as it loads at 48 kHz in 256-sample blocks, 10.0 s, 24-bit stereo with fixed deterministic RNG seeds (sustained open C4, 16 rapid E4 re-plucks under sustain, high-register A5–E6 fluorocarbon melody, and a rolled Cmaj7 chord), matched on whole-file RMS to B (`-25.7313 dBFS`):

- **A**: `0799426` (pre-`ProtocodusDSP` baseline; raw RMS `-25.7314 dBFS`, trim `+0.000017 dB`, `A - B` null `-116.11 dBFS` RMS).
- **B**: `3b1a29e` (`0.4.73`, `ProtocodusDSP v0.25.0`, hand/legato/chord fixes, AVX2/FMA3 `BodyBank::render`; raw RMS `-25.7313 dBFS`, trim `0.0000 dB`).
- **C**: `3b1a29e` + `aculele-C.patch` (original four-change candidate; raw RMS `-25.5072 dBFS`, trim `-0.2242 dB`; `B - C` matched null `-30.60 dBFS` RMS / `-9.19 dBFS` peak: `-25.37 dBFS` RMS on rapid E4 re-plucks, `-59.37 dBFS` RMS on the high A5–E6 melody, `-63.93 dBFS` RMS on open C4 sustain, and `-56.40 dBFS` RMS on the rolled Cmaj7 chord).

Kept outside the checkout with its `key.md`, not committed. The owner selected **C** on 2026-12-08, whose largest audible difference (`-25.37 dBFS` RMS on rapid re-plucks) came from the withheld `FingerContact` change.

**Measured B-to-0.4.74 difference.** Across the seven factory preset demos rendered against `0.4.73` (`3b1a29e`, matched on whole-file RMS to `B`), the shipped two-change `0.4.74` engine nulls at:

- `01-concert-strum.wav`: `-65.53 dBFS` RMS (`-42.91 dB` re `B`, peak `-45.12 dBFS`, trim `+0.0158 dB`)
- `02-soprano-d-tuning.wav`: `-62.73 dBFS` RMS (`-41.75 dB` re `B`, peak `-41.86 dBFS`, trim `+0.0127 dB`)
- `03-tenor-fluorocarbon-fingerstyle.wav`: `-79.23 dBFS` RMS (`-53.36 dB` re `B`, peak `-56.37 dBFS`, trim `+0.0068 dB`)
- `04-low-g-tenor.wav`: `-68.53 dBFS` RMS (`-43.75 dB` re `B`, peak `-44.38 dBFS`, trim `+0.0218 dB`)
- `05-soprano-thumb.wav` (pure pad downstrokes, no `PickBendingProfile`): `-123.95 dBFS` RMS (`-99.32 dB` re `B`, peak `-100.74 dBFS`, trim `0.0000 dB`)
- `06-tenor-picked-melody.wav`: `-62.27 dBFS` RMS (`-37.71 dB` re `B`, peak `-37.26 dBFS`, trim `+0.0311 dB`)
- `07-concert-piezo-stage.wav`: `-65.15 dBFS` RMS (`-42.38 dB` re `B`, peak `-40.00 dBFS`, trim `+0.0125 dB`)

**Chosen.** Adopted under the owner's standing rule; **the shipped two-change `0.4.74` subset itself has not yet been heard separately by the owner** (an isolated A/B against `0.4.73` remains to be heard). `Aculele.Levels` and `Aculele.CpuBudget` pass without re-pinning `LevelMatchData.h` or any preset `Output` trim.

## 2026-12-07 — legato lines and overlapped chord changes stay in one hand, 0.4.72 (A/B set; adopted under the owner's standing rule, not yet heard)

**What was decided.** Ported Acustra's three hand-preserving allocator updates
(Acustra `1.9.67`–`1.9.69`) to Aculele:
1. `PerformanceRealism::legatoLines` (Acustra `1.9.67`, not yet chosen by ear
   in Acustra): when consecutive notes' keys overlap by up to
   `legatoOverlapSeconds` (`0.15f`, well below Aculele's shortest demo overlap
   of `0.652 s` on *Tenor Fluorocarbon Fingerstyle*), the next note stays on the
   preceding string when the nearest free string would stretch further than
   `legatoReach` (`0.5` frets).
2. `PerformanceRealism::chordChangeTakesHand` (Acustra `1.9.69`, committed as
   a candidate with no letter chosen yet in Acustra): an overlapped chord
   change may take strings held by the outgoing chord when doing so avoids an
   unnecessary jump or stretch across the ukulele's re-entrant strings.
3. `PerformanceRealism::formingChordMovesSounded` and the 40 ms vacated-string
   stop (Acustra `1.9.68`, shipped there under a chord-in-one-hand choice): a
   rolled chord still forming inside the 30 ms chord window may refret an
   already-sounded note and stops the vacated string in `0.04 s` (chosen by
   hand) instead of `0.32 s`.

Because the ukulele's re-entrant G and C strings change which strings are open
and free relative to guitar, Acustra's sets do not settle this for Aculele.

**Letters.** A: 0.4.71 allocator behaviour (`legatoLines`,
`chordChangeTakesHand`, `formingChordMovesSounded` all off). B: 0.4.72 as
shipped (all three on, preserving 0.4.39's `|X|` pick-release polarity via
`pickReleaseDirection = true`). Rendered through *Low G Tenor* as it loads, at
48 kHz in 256-sample blocks through `Performer`, 6.5 s, 24-bit stereo:
- 0.05–2.75 s: overlapped ascending legato scale (`E4..G5`, 20 ms overlap);
- 3.20–4.10 s: overlapped chord change (`{C#4, F4}` overlapped by `{G#4, E5}`);
- 4.40–5.30 s: rolled forming chord (`G#4`, `E5` 10 ms apart).

Whole-file RMS is `-26.08 dBFS` for A and `-26.37 dBFS` for B (`+0.291 dB` trim
applied to B to match A); the matched null residual of B against A is `-6.94 dB`
(peak difference `-14.20 dBFS`). Saved locally under
`/tmp/aculele-listening/2026-12-07-hand-legato-chord/` with its `key.md`, not
committed. All seven preset demos are bit-identical to 0.4.71.

**Chosen.** B, adopted under the owner's standing rule, not yet heard.

## 2026-11-17 — a played string stops summing its stretch 30 dB down, not 40 dB, 0.4.70 (A/B set; the owner chose B)

**What was decided.** A played string sums its own lengthwise stretch
(`renderStringAxialForce`) until its bridge force has fallen a set distance
from its peak. After that the ring rings out on what it holds, and a re-pluck
starts the sum again. Since 0.4.56 that distance had been 40 dB, where the
force the stretch would still add stands 80 dB under its own peak. The CPU
pass of 2026-11-16 measured a 30 dB gate, where that force stands 60 dB under.
On the 63 test renders, the largest null against 40 dB is 59.0 dB under the
render's RMS, with a peak of -41.4 dBFS. That render is the hand-then-bend
phrase, where struck strings are let go and bent two octaves. Every demo stays
80.7 dB or more under. That grades it a listening decision, not a measured
inaudible one ([measurement](benchmarks/cpu-2026-11-16.md)).

**Letters.** A: 0.4.69 (`bf7308f`), built the way Reason builds the device.
B: A with `quietDrive` at 0.0316 (-30 dB) in place of 0.01 (-40 dB). The
material is Concert Strum as it loads, at 48 kHz in 256-sample blocks through
the Performer, 15 s, 24-bit:
- two chords, each held 4 s and bent up a whole tone and back;
- then C5 and E5 alone, each held and bent.

The bends come while the strings ring 30-40 dB down, where the two gates
differ. Both files are -30.7 dBFS on whole-file RMS, so B's trim was 0.00 dB.
The null of B against A is 71.3 dB under A's RMS, with a peak of -74.0 dBFS.
Its largest part falls during the first chord's bend, 47 dB under that
second's level. The set is in the project files under
`aculele/listening/2026-11-16-bent-ring/` with its `key.md`, not committed.

**Chosen.** B, by ear. The owner's verdict on 2026-11-17 was "b is ok".

**What it licensed.** The 30 dB gate (`quietDrive` 0.0316228) as 0.4.70, for
1.5% less CPU than 0.4.69 on the Reason-like build: 1.0-2.4% on the demos and
2.0-3.3% on the stress phrases.
The gate trades a force 60 dB under its own peak for CPU. It is not a physical
constant fitted by ear, and no gate under 30 dB was measured or offered.

## 2026-11-16 — a soft pluck takes its force off the saddle over its own release, 0.4.68 (measured on the model; adopted under the owner's standing rule, not yet heard)

**What was decided.** Before a pluck lets go, the saddle carries the string's
held force, and the release gives it back to the bridge (the whole of it
since 0.4.56). The string's wave has had a slow release smoothed into it over
the whole period since 0.4.35, at the pad's, nail's or pick's own slip time,
but the saddle's force was still let go in one sample. The two are one event
through one contact, and the model had them at different speeds: one sample
after a velocity-32 thumb let an E4 go, the bridge felt 0.99 of the force it
felt 16 samples on. The candidate takes the force off the saddle through one
pole at the stroke's own slip (the pad's actual contact time, or the edge's),
for every technique. Acustra made the same change for its pads in 1.9.46,
measured against its recordings, and left its pick as it was; here the pick
and the nails take it too, since a hard edge's pole is near zero and sheds
the force at once as before.

**Letters.** A: 0.4.67 (`3f4d8e3`). B: the candidate. Three soft phrases
(velocities 20-58, 96 bpm) through Soprano Thumb, Tenor Fluorocarbon
Fingerstyle and Concert Strum as they ship, 48 kHz, 256-sample blocks,
24-bit stereo. B was matched to A on whole-file RMS: trims +0.000, +0.006 and
+0.001 dB; the matched difference stands 30.1, 29.5 and 28.8 dB under A. The
set is in the project files under
`aculele/listening/2026-11-16-release-step-slip/` with its `key.md`, not
committed.

**Measured.** B minus A in dB, the median over C4, E4, A4, E5 and A5 on
Concert Strum's controls, each note alone:

| Picking | Band and span | 20 | 50 | 90 | 127 |
| --- | --- | ---: | ---: | ---: | ---: |
| Thumb | 3-8 kHz, first 5 ms | -10.0 | -4.9 | -3.3 | -1.4 |
| Thumb | 8-16 kHz, first 5 ms | -12.1 | -8.8 | -4.5 | -1.0 |
| Thumb | 3-8 kHz, first 30 ms | -5.0 | -1.5 | -0.6 | -0.3 |
| Pick | 3-8 kHz, first 5 ms | -4.9 | -0.7 | -0.1 | -0.1 |
| Finger (nails) | 3-8 kHz, first 5 ms | -2.0 | -0.3 | 0.0 | -0.1 |

The top's knock (60-300 Hz over the first 50 ms) stays within 0.3 dB in the
median, 1.2 dB at most (a velocity-20 thumb), and every whole note within
0.2 dB. A soft G5 and A5's loudest millisecond above 6 kHz
(`Aculele.ThumbDynamics`) falls from 22 dB under the note's mean power to
34-37 dB under. The FreePats tenor, recorded at one unstated dynamic, moves
0-2.5 dB against the velocity-90 render on that measure and neither confirms
nor rejects the change: the ground is the model's own consistency, not a
recording.

**Chosen.** B, under the owner's standing rule that the candidate wins unless
they say otherwise; the owner has not listened yet.

**What it licensed.** The slip pole on the saddle's held force for every
technique (`AculeleEngine::initialisePluck`, `process`), the level re-pin
(`AculeleLevels --write`) and Low G Tenor's Output from -1.5 to -1.4 dB: its
piezo read -10.50 VU, on the 1.5 dB Capture bound, and the change moved it
past the bound by less than 0.01 dB. A pads-only version, as Acustra has it, is the fallback if the owner
hears the pick or the nails lose something. Nothing here licenses changing a
slip time: both the wave and the force take the times the release law
already had ([review](validation/physical-model-review-2026-11-16.md)).

## 2026-11-14 — four-string upstroke tilt midpoint and spatial Nyquist stride in the stretch sum, 0.4.67 (two A/B sets; the owner approved B in both)

**What was decided.** Two non-bit-exact changes, each isolated in its own A/B
set against 0.4.66 (`886a7a9`):

- **The upstroke string-tilt midpoint.** `AculeleEngine::initialisePluck`
  carried GuitarSet's per-string upstroke tilt around `(stringIndex - 2.5f)`,
  the midpoint between strings 2 and 3 of Acustra's 6-string guitar
  (`stringIndex` in `0..5`). On Aculele's 4 ukulele strings (`0..3`),
  `stringIndex - 2.5f` evaluated to `{-2.5, -1.5, -0.5, +0.5}`, shifting every
  ukulele string down by one extra string step (`-0.30 dB` with `strokeEdges`
  on, `-0.90 dB` with `strokeEdges` off) relative to `upstrokeMidNeckDb = -1.2`
  dB. Centring on `0.5f * (stringCount - 1) = 1.5f` places the zero-tilt point
  between the C4 and E4 strings (`{-1.5, -0.5, +0.5, +1.5}`).
- **The spatial cell stride of the string-stretch sum.** `designStringAxialForce`
  stepped along the transverse delay line by `floor(rate / (4.0 * cutoff))`
  (`cutoff = min(f_longitudinal_1, 5000 Hz)`), 2x oversampling the spatial
  cutoff (`stride = 2..3` samples per cell at 48 kHz). Stepping at the spatial
  Nyquist rate `floor(rate / (2.0 * cutoff))` (`stride = 4..6` at 48 kHz) halves
  the cells summed in `sumAxialCells` on every sample while keeping full
  host-rate temporal evaluation (zero reduced-rate temporal fold-back, `-301.7`
  to `-307.7 dB` across 44.1–192 kHz in `Aculele.StringAxialForce`) and the same
  8th-order output band filter at `2 * cutoff`.

**The letters.** Both sets play the opening 7.2 s of `01-concert-strum.mid` on
factory preset `01` (*Concert Strum*) with natural ring-out to 9.200 s through
the shipping `Performer` at 48 kHz, 256-sample blocks, seed `20261017`, 24-bit
stereo WAV (`diagnostics/ab-listening-2026-11-14/aculele/`, uncommitted per
`CLAUDE.md`, each with its `key.md`):

- **`01-upstroke-string-tilt`.**
  - A: 0.4.66 (`stringIndex - 2.5f`).
  - B: `stringIndex - 1.5f` (`0.5f * (stringCount - 1)`).
  - B was matched to A on whole-file RMS (`-22.5815 dBFS`), `-0.0663 dB` trim;
    the RMS-matched null is `-56.70 dBFS` (`-34.12 dB` relative to A's RMS).
- **`02-axial-spatial-stride`.**
  - A: 0.4.66 (`floor(rate / (4.0 * cutoff))`).
  - B: `floor(rate / (2.0 * cutoff))`.
  - B was matched to A on whole-file RMS (`-22.5815 dBFS`), `+0.0005 dB` trim;
    the RMS-matched null is `-77.18 dBFS` (`-54.60 dB` relative to A's RMS;
    `-78.22 dBFS` / `-52.90 dB` on *Tenor Fluorocarbon Fingerstyle*). Calling-thread
    CPU falls by 12.7% across the seven demos and stress phrases (`8.5%`–`15.2%`
    per preset), bringing every factory demo's worst 256-sample block below 10%.

**What was chosen.** B in both sets. The owner replied: “approvel all b and
push”. Recorded as the owner's selection approving both B candidates.

**What it licensed.**
- `AculeleEngine::initialisePluck` centres `upstrokeTiltDbPerString` on
  `0.5f * static_cast<float>(stringCount - 1)` (`1.5f`).
- `AculeleEngine::designStringAxialForce` sets `axial.stride` from
  `std::floor(rate / (2.0 * cutoff))`.
- `Aculele.Levels` passes unchanged on every preset, Picking and Capture without
  re-pinning `LevelMatchData.h` or any preset `Output` trim.

## 2026-11-09 — the release gives back the whole held force, and open strings lose nothing at the nut, 0.4.56 (two A/B sets; the owner chose B in both)

**What was decided.** Two audible changes, each with its own set:

- **The release knock.** A pluck's release gives the saddle back the
  string's held force. Acustra gave back 0.45 of it, a by-ear guitar value
  that Aculele inherited. The physical value is 1.0. At 1.0 the knock
  matches the FreePats tenor's air-mode knock within 0.2 dB, and the onset's
  1-2 kHz click is least, in a sweep from 0 to 1.6. The owner kept the
  shipping knock over the Knock Finder's cuts at 0.4.17. That choice was
  between keeping the knock and cutting it, not about its size, so this set
  asks the size question.
- **The open-string ring.** 0.4.54 put Acustra's authored 0.0074 dB per
  round trip back on the open strings. 0.4.33 had removed it when it fitted
  the open/fretted contrast against five sampled ukuleles. The FreePats
  tenor's open notes ring longer than either engine's.

**The letters.** Both sets play Concert Strum as it loads, through
`AculeleProbe` at 48 kHz in 256-sample blocks. Each B is 0.4.55 with that one
change. Neither set is committed: they are in the project's
`aculele/listening/2026-11-09-release-knock/` and
`2026-11-09-open-string-ring/`, each with its `key.md`.

- **Release knock.** Single notes at velocities 45, 85 and 120, 28 s.
  - A: 0.4.55, 0.45 of the force.
  - B: the whole force.
  - B was matched to A on whole-file RMS, -0.02 dB; the null is -27.4 dB.
- **Open-string ring.** Open C4, E4, A4 and G4 held 3.5 s each, then a C
  chord let ring, 22 s.
  - A: 0.4.55, with the nut loss.
  - B: no nut loss.
  - B was matched on RMS, -0.46 dB; the null is -21.8 dB.

**What was chosen.** B in both sets. They were first adopted under the
owner's standing rule to lean toward candidates; the owner then chose them on
2026-11-09 ("take candidate"). The message did not say whether the sets
were heard, so this is the owner's choice, not recorded as one made by ear.

**What it licensed.**
- The `releaseStepShare` constant is gone: the release gives back the whole
  force.
- `withStringStopLoss` is gone: open strings take no stop loss, and
  `fretStopLossDb` (0.022) stays as fitted.
- `LevelMatchData.h` was re-pinned, and Tenor Picked Melody's Output moved
  from -1.0 to -1.2 dB.
- Neither change fits a number. The quiet-string gate on the stretch sum in
  the same release changes the output 82 dB or more under it and needed no
  set ([validation](validation/attack-and-sustain-2026-11-09.md)).

## 2026-11-08 — owner accepts the physical-model review candidates

The owner instructed: “use all candidates” after receiving the private
20-pair A/B review for Acustra, Aculele, Aculyre and Acukoto. This accepts
the B mechanisms in that review, including the combined physical/circuit,
output-calibration and stability fixes. It is the owner's selection, not an
inferred listening score or a claim of complete physical-model accuracy.

For this instrument the accepted combined DSP snapshot is `3aa71975cb240cb2546ffbe8cc88408e88530bca`.
Existing isolated A/B files and their separate keys remain frozen. Earlier
integration clips do not roll the engine back to their intermediate pins.
The rejected axial-FIR prototypes and analytical ADAA alternative were never
part of the listening candidates. Full axial-source anti-aliasing is a new
investigation; its numerical accuracy and runtime still require validation.

## 2026-11-07 — the top keeps the guitar's thickness; a 0.848 thickness pin is not taken (decided by measurement, not by ear)

**What was decided.** Whether the scaled guitar banks keep the guitar's top
thickness (the plate law, f ~ 1/A_p, m ~ A_p) or take one ukulele top
thickness relative to it, h, so that f ~ h/A_p and m ~ A_p h, to bring T1
down to the measured ukuleles (Sunta's concert at 395 Hz).

**The candidates.**

- A, the shipping engine (0.4.46): the guitar's thickness.
- B: h = 0.848, pinned so Concert Mahogany's T1 reads 395 Hz, with the bridge
  ratio re-pinned 0.983 to 0.818, the radiation shelves to -1.95/-1.13/-1.36
  dB, the levels rewritten and five presets' Output re-trimmed. Measured with
  it, the plate band's count scaled by top area (Elie et al.'s Eq. 4).

**Decided.** A, by the measurements
([validation](validation/top-thickness-2026-11-07.md)); B and the density
change are rejected, and nobody listened. B turned `Aculele.Tuning`,
`Vibrato`, `StringAxialForce` and `FingerLookahead` red at their limits, moved
the concert's T1 coincidence from the open A to the open G (0.27 s/kg at
394 Hz) instead of removing it, made both Low G tenors less even (level SD
2.3 to 2.7 and 2.0 to 2.5 dB, steps up to 10 dB) and less in tune (worst
fundamental 10-12 cents against 6-8), and moved A0 away from the three
measured tenors. The density change needs 244-271 of the 232 body slots on
the concert and tenor and did not bring their fluctuation toward the
measured soprano's.

**What it licensed.** Nothing ships; the engine, levels and presets stay at
0.4.46. The concert's T1 on its open A stays a known gap. A later attempt
must first solve the coupled polarisation tuning and vibrato near T1, and
move the box or the string set with T1 so it does not land on another open
string.

The earlier 2026-11-07 entries stand.

## 2026-11-07 — the bridge's plate-mode residues keep the uniform 1/A_p scaling, 0.4.46 (decided by measurement, not by ear)

**What was decided.** How `scalePlateBridgeResidues` scales a plate mode's
bridge residues when the guitar bank is morphed to a ukulele's top. The lever
arms are physical lengths (`saddleLeverArm`, 13.3 mm string spacing over the
archive's 21.6 mm half-separation) and a mode shape's slope goes as A_p^-1/2
on the equal-thickness law, so 0.4.38's argument that the bridge span shrinks
with the top (a ~ A_p^1/2) does not hold. Its uniform scaling stays anyway,
as a pinned choice, not as physics.

**The candidates.**

- A, shipping since 0.4.38: heave, cross and rock all by 1/A_p.
- B, the scaling consistent with the law: heave 1/A_p, cross 1/A_p^1.5, rock
  1/A_p^2, the plate modes' moment radiation residues by a further
  A_p^-1/2, the bridge ratio re-pinned 0.983 to 0.917 and the radiation
  shelves to -1.79/-1.42/-0.85 dB.

Both were measured with the plate band change of 0.4.46 in place
([note survey](validation/note-survey-2026-11-07.md)). B evened the keys of
three presets by 0.15-0.3 dB SD over C4-C6 but made the strings less even:
the G string's lead over the four strings' mean 2.7-4.2 dB against 1.9-3.5,
the cells' level SD 2.92-3.17 against 2.65-2.88, one pitch on two strings
4.5-6.0 dB apart against 3.6-5.5. It brought Concert Mahogany's rocking mode
near 638 Hz back to 0.34 and 0.21 s/kg at the A and G strings (0.13 and
0.05 under A), and it failed `Aculele.Vibrato` and `Aculele.StringAxialForce` on
notes at 587 Hz, 1.4 semitones under that mode; its bridge ratio alone failed
`Aculele.ConstructionChange`'s piezo bound (54.3 dB under the chord against
55).

**Decided.** A, by the measurements above; nobody listened to B. The bank is
a guitar's bridge stretched to a ukulele's top, and the consistent scaling
does not make it play like one.

**What it licensed.** `scalePlateBridgeResidues` keeps the uniform 1/A_p and
its comment says why; `ukuleleTopMobilityRatio` stays 0.983. 0.4.46 ships
the plate band's new lower edge (a mode belongs to the band when its
cluster reaches 1 kHz) and one pass after the cluster draw that brings the
band to its mean over each sixth of an octave, with the radiation shelves
re-pinned for them to -2.88/-1.36/-1.16 dB and four presets' Output
re-trimmed.

**Listening set.** A/B of that plate band change (A 0.4.45, B 0.4.46; the A
string chromatically to the 18th fret and back on Tenor Picked Melody and
Concert Strum, RMS-matched, B trimmed +0.34 and -0.53 dB) was rendered to the
project's files under `aculele/listening-tests/2026-11-07-plate-band/` with
its `key.md`, not committed. Nobody had listened when 0.4.46 was committed;
the owner then listened and chose B, by ear, on 2026-11-07.

## 2026-11-06 — the finger's shifts: level by ear, and no two alike, 0.4.45 (level chosen by the owner on Acustra; the variation chosen by the owner by ear)

**What was decided.** These are Acustra 1.9.24's changes, ported (see its
`Docs/decisions.md`). The owner chose the slide's level by ear on Acustra,
between +0 and +12 dB, so the arrival share goes from 0.002 to 0.004. Each
shift draws its own:

- pressure (5 dB spread about the chosen level's power);
- pace;
- settling time;
- touch-down point.

The friction also wanders along each slide (3 dB, below 12 Hz). All spreads
are authored.

**What it was tested with.** `listening-tests/aculele-2026-11-06-varied-slides/`:
the earlier melody, and C#4-D#4 on the C string twelve times, Tenor
Fluorocarbon Fingerstyle. A is 0.4.44 and B is 0.4.45, both with Finger
Lookahead on, RMS matched within 0.04 dB. The slide alone, isolated by a
render with its share at zero, reads -69.2 dBFS mean, SD 1.3 dB, in A. In B
it reads -68.8 dBFS mean, SD 5.0 dB: the shorter and later touches take back
most of the +6 dB on nylon's short shifts.

**Verdict.** The level follows the owner's choice on Acustra. The variation
is B, chosen by the owner by ear on the A/B set above (2026-11-06).

## 2026-11-06 — fingers slide between frets, and Finger Lookahead, 0.4.44 (A–Z set; C adopted under the owner's standing rule, not yet heard)

**What was decided.** The owner asked for fret noise and finger movement in
Acustra and Aculele, only where it is physically justified, and allowed a
switch that costs 50 ms of latency for more of it. Aculele, forked from
Acustra 1.9.0, had the sliding-finger contact but no shift arrival. The
contact was also silent, because only wound strings rubbed. Three changes:

- Acustra's 1.9.13 shift arrival is ported. A note that takes a string at a
  different fret from a finger still down, or lifted under 0.25 s ago, starts
  the finger short of its fret. The finger decelerates in at the speed of a
  0.12 s shift. These figures are authored, as in Acustra.
- A plain string rubs too. A fingertip on a smooth monofilament has no
  winding to cross. Its own ridges, about 0.45 mm apart (Scheibert et al.,
  Science 323 (2009) 1503), set the friction band's centre at the speed over
  that spacing. The level, a quarter (-12 dB) of the wound strings' share, is
  authored. Ridges and squeak stay with wound strings, which no ukulele preset
  has.
- Finger Lookahead, shared with Acustra 1.9.23, holds every event back 50 ms.
  The finger lets go of the old note and slides on a minimum-jerk path (Flash
  and Hogan 1985) that lands on the sample before the pluck.

**What it was tested with.** A legato melody climbing the A and C strings,
preset Tenor Fluorocarbon Fingerstyle, at its own Release Noise and at 50%
(`listening-tests/aculele-2026-11-06-fret-noise-finger-lookahead/` in the
project files). A is 0.4.43. B is 0.4.44 as shipped. C is 0.4.44 with Finger
Lookahead on, aligned by dropping the first 50 ms. RMS matched (B -0.00 dB,
C +0.06 dB). B differs from A by -52 dB re A over the phrase.

**Verdict.** C (and with it B, the default), adopted under the owner's
standing rule; not yet heard. Finger Lookahead is a Performer switch with
no front end yet.

## 2026-11-05 — each pluck's force wanders within ±2.5 dB, 0.4.42 (sized to a measurement; the owner chose B)

**What was decided.** The owner heard the start of every pluck as "the same
every time, robotic", and of three measured differences against a real
tenor (FreePats, CC0) picked "too alike, too loud maybe". Too loud is not
borne out: against its own ring, the tenor fluorocarbon's attack stands
within 1-2 dB of the recording's, and only the nylon Concert's first 60 ms
stand 1-2 dB further over theirs, against a fluorocarbon recording, so
nothing changes for it. Too alike is: a note's takes differ in level by
0.86-0.89 dB (SD) where the Leolani ukulele's, through a DI, differ by 1.56
and Guffland's by 2.45, and in brightness by 1.5-2.6 dB where both packs'
differ by 3.6-4.0. Nothing identified moves the brightness (see the
benchmark's 0.4.32 section), so only the level is answered. The single
pluck's force residual, an authored ±1 dB, is re-pinned to a measured
spread, and two pinnings are defensible: the ukulele DI's takes (±2.5 dB
gives 1.50-1.59 dB) or a guitarist's finger takes, the Eastman's 1.09 dB
(±1.6 dB gives 1.12-1.14). On 0.4.32 ±2 and ±3 dB had failed
`Aculele.Levels`; on 0.4.41 both widths pass with the table re-pinned and
the trims moved
(`Docs/validation/sample-pack-benchmark-2026-10-29.md`, 0.4.42).

**The letters.** C5 six times, a line G4 A4 C5 E5 D5 C5 A4 G4 in eighths,
E4 six times and a held C5, velocity 90 at 120 bpm, on Concert Strum,
Tenor Fluorocarbon Fingerstyle and Tenor Picked Melody as each loads,
through `AculeleProbe` at 48 kHz in 256-sample blocks. Each letter with its
own re-pinned level table and trims:

- A: the shipping engine (0.4.41), ±1 dB.
- B: ±2.5 dB, the DI's spread.
- C: ±1.6 dB, the guitarist's.

Whole-file RMS matched to A; trims for B -0.45, -0.38 and +0.85 dB, for C
-0.05, -0.15 and +0.39 dB. In the project's
`aculele/listening/2026-11-05-pluck-force/`, with its `key.md`.

**Chosen.** B, by the owner on 2026-11-06, asked which spread to merge with
the lettered set in hand; whether the choice was made by ear is not
recorded.

**What it licensed.** The residual's half-width, 2.5 dB, fitted to one
pack's takes. No ukulele player's force has been measured: it is the width
that, with the pluck point, angle and nail share Aculele already draws,
gives the DI's level spread. Strummed chords keep their authored ±1 dB.
`LevelMatchData.h` was re-pinned; Soprano D Tuning's Output moved +1.7 to
+1.4 dB, Tenor Fluorocarbon Fingerstyle's -0.6 to -0.4, Tenor Picked
Melody's -2.1 to -2.4 and Soprano Thumb's -0.2 to -0.1. The demos' level
moves -0.3 to +0.4 dB.

## 2026-11-05 — a string's own stretch presses on the saddle, 0.4.41 (measured; the owner chose B)

**What was decided.** The owner asked for subtle, meaningful physical
phenomena and random artefacts that make Aculele sound more real. The random
side is already there: each pluck draws its own force, release angle and
landing point, each contact its own pitch, and each strum its own timing and
speed. What a real string does and Aculele did not is stretch: a swinging
string is longer than a straight one, so its tension rises and falls twice a
cycle, and the longitudinal waves that carry that change press the saddle
into the top through the break angle. Bank and Sujbert's axial force
(JASA 117, 2005) does this, and Acustra has carried it since 1.9.14. On a
harp's polymer and gut strings it is audible (Woodhouse, JSV 523 (2022)
116669). It needs no new constant: the strings' axial stiffness, mass and
loss factor are those their bends and bending already use, and the
12-degree break angle is the one the engine already had. That angle is
Acustra's authored value; no ukulele's is published (README, Known gaps).
Other candidates were set aside for want of a source for their size: an
open string's tuning error, fret buzz, a microphone noise floor, and a
louder release noise.

**The letters.** One tab phrase (loud notes high on each string, a fast run
up the A string to the 14th fret and back, hard C and F strums) on Concert
Strum, Tenor Picked Melody and Low G Tenor, each as it loads. A 0.4.40 as
shipping; B 0.4.41 with the force, which renders bit-identical to A with it
switched off. Whole-file RMS matched to A; trims on B -0.03, +0.03 and
-0.02 dB. In the project's `aculele/listening/2026-11-05-realism/`, with its
`key.md`.

**Measured.** The difference B - A stands 21-39 dB under each of the seven
demos and 26-30 dB under the three listening files. It is largest in a loud
note's first quarter second: 16-17 dB under a picked fluorocarbon note
between 1.5 and 6 kHz, and on nylon mostly at twice the note's frequency.
The demos' level moves under 0.05 dB and every preset still reads within
0.1 dB of -9 VU (`AculeleLevels --report`), so `LevelMatchData.h` and the
trims stay. CPU over the seven demos rises from 0.072-0.084x to
0.080-0.107x realtime on the development machine. `Aculele.StringAxialForce`
checks the force against independent arithmetic from the string table.

**Chosen.** B, by the owner on 2026-11-05, asked whether to merge it with the
lettered set in hand; whether the choice was made by ear is not recorded.

**What it licensed.** `renderStringAxialForce` and its design, Acustra
1.9.21's, with Aculele's strings; `PerformanceRealism::stringAxialForce` and
`axialWaves` switch it.

## 2026-11-05 — the nylon sets take the fluorocarbon C, 0.4.40 (measured; the owner chose B)

**What was decided.** The owner asked for every Shape, Wood and Picking to be
more consistent in level, tone and resonance, and for the strings to sound
smoother and more even. `Tools/AculeleEvenness.cpp` measured all 48 cells
([evenness](validation/evenness-2026-11-05.md)). Level across cells was
already matched (`LevelMatchData.h`, every cell and Capture within 0.9 dB of
-9 VU). The Pickings' and Woods' brightness differ by design. The one string
out of line was D'Addario's unwound nylon C: in every cell its share above
2.5 kHz sat 4.8-22 dB under the four strings' mean, and under Pick its level
4.5 dB under. It is also the one nylon string outside the five sample packs'
stiffness and top-end fall
([benchmark](validation/sample-pack-benchmark-2026-10-29.md)). Two other
levers were measured and not taken: plucking the Pick at the Finger's distance
closes its C-string gap but takes away the pick's tone, and a per-note level
table would fit a curve, which the A–Z limit forbids.

**The letters.** One tab phrase (the open strings, a melody across all four, a
climb up the C string to G4 answered by the open G, three chords) on Concert
Strum, Concert Strum on Pick, Soprano Thumb and Low G Tenor, each as it loads.
A 0.4.39 as shipping; B 0.4.40, the nylon sets with Worth's fluorocarbon C,
levels and trims re-pinned. Whole-file RMS matched to A; trims on B +0.00,
-0.07, -0.49 and -0.24 dB. In the project's
`aculele/listening/2026-11-05-c-string/`, with its `key.md`.

**Chosen.** B, by the owner on 2026-11-05, asked whether to merge it with the
lettered set in hand; whether the choice was made by ear is not recorded. It
sits beside the owner's two choices by ear to keep nylon (2026-10-29,
2026-10-30): those compared whole sets, and this changes the C string alone.

**What it licensed.** `stringConstruction` gives the nylon sets the
fluorocarbon set's C; the force law keeps EJ65C as sold for its reference
tension, so no other string's force moves. Across the 48 cells the brightest
string against the dullest went from 25.1 to 9.7 dB on average, the loudest
against the quietest from 4.2 to 3.3 dB. `LevelMatchData.h` was re-pinned and
four presets' Output moved 0.1-0.2 dB. The open C now rings on longer under
other strings; its octave sits a semitone under C#5 on the G string, so
`Aculele.Vibrato` tracks its full depth on D5 at the G string's 7th fret.

## 2026-11-03 — the pick and nail release keeps one polarity, 0.4.39 (the polarity chosen by ear: B; the sweep measured)

**What was decided.** The plectrum release's hump solves h^2 V + 2 h X = share D
(`writePickRelease`), where V is the hump's own energy and X its cross term
with the rest of the release. The solution took X's sign as its own, on the
grounds that the string does not hear the hump's polarity because the two
components are in quadrature. They are only in the continuum: on the 48 kHz
grid X is a rounding residue near zero (a median 2% of sqrt(share D V) over
the solves of a note at velocity 50-127), its sign changes at one velocity
per note, and the string answers. Measured at 44.1, 48 and 96 kHz on Concert
Strum, adjacent velocities differed by up to 9 dB in the 2.5-3 kHz band of the
first 20 ms and up to 5 dB in the share above 2.5 kHz over 80-330 ms (Finger
E4 between velocities 106 and 107, Finger A4 between 111 and 112, Pick E4 and
A4 between 90 and 92). Keeping one polarity brings both to 0.2 dB or less.
Which polarity is the open question: the model derives both.

**The letters.** Concert Strum, 48 kHz, two phrases of single notes at
velocities that straddle the flips (Finger E4 98-127, Pick A4 88-127), whole-file
RMS-matched to A (trims in dB): A (0.00) 0.4.38 as shipping; B (+0.10) the
hump keeps the polarity of X >= 0, which 7 in 10 of the demos' solves already
had, so it equals A wherever X >= 0; C (-0.21) the mirror, the opposite
polarity everywhere. B and C differ by up to 3.3 dB in that band's first 20 ms
and by up to 4 dB in the share above 2.5 kHz over 80-330 ms. In the project's
`aculele/listening/2026-11-03-pick-release-polarity/`, with its `key.md`.

**Chosen.** B, by the owner on 2026-11-03, from the lettered A, B, C set.
The steps between neighbouring velocities are measured; the choice between
the two polarities is not.

**What it licensed.** B as shipped in 0.4.39. Where X < 0 the cross term is
taken as |X|, which adds the hump's energy 0.5 dB short at X/sqrt(share D V) =
0.03 and is continuous in velocity. The preset levels move by 0.18 dB VU at
most, inside `Aculele.Levels`' check, so `LevelMatchData.h` is unchanged.

## 2026-11-02 — bridge-rocking scaling, asymmetric plate-band cluster bounds, and high-fret pluck reach, 0.4.38 (measured; A/B demos rendered)

**What was decided.** Five model fixes and physical improvements:

- **Bridge-rocking residue scaling (`scalePlateBridgeResidues`)**: `buildBodyConfiguration` previously scaled the bridge's translational residue by `plateFrequency` ($1/A_p$) and its rotational rocking residue by `plateFrequency * plateFrequency` ($1/A_p^2$), assuming the outer strings' moment arm $b_s$ scaled down by $A_p^{1/4}$ while `ukuleleStringOffsets` kept the normalized offsets $\pm 0.583, \pm 0.194$. That inflated the rocking admittance $b_s^2 Y_{\theta\theta}$ by $1/A_p \approx 2.63$ relative to heave, creating a non-radiating 638-659 Hz bridge-rocking sink on the outer G and A strings (peak conductance $0.342\text{ s/kg}$ vs $0.088\text{ s/kg}$ on C/E, and 1-6 kHz mean conductance $2.05\times$ C/E's) that drained A4 frets 3-7 (`C5-E5`) and G4 frets 4-5 (`B4-C5`) by 4.5-12 dB. Scaling `heave`, `cross` and `rock` uniformly by `plateFrequency` ($1/A_p$, matching equal outer-string span across the bridge) reduces the G/A peak conductance to $0.095\text{ s/kg}$ and equalizes G/A and C/E 1-6 kHz conductance within 18%. `ukuleleTopMobilityRatio` re-pinned `0.917 -> 0.983` so Concert Mahogany's C string keeps Elie et al.'s $0.009\text{ s/kg}$.
- **1-4.4 kHz plate-band cluster bounds (`buildBodyConfiguration`)**: `configuration.modes` combines `g21` and `steelJointKept`, two fits of the same guitar body whose low plate modes sit 4-8 Hz apart. Taking a single symmetric bound `ratio = min(lowRatio, highRatio)` choked both twin modes to `members = 1`, leaving unsplit needle peaks at 1226 Hz (Concert), 1674 Hz (Soprano) and 1038 Hz (Tenor) and a spectral hole below them. Bounding each cluster's lower and upper extent separately by `lowRatio` and `highRatio` lets the lower twin spread downward and the upper twin spread upward, raising the 1-4.4 kHz mode count from 39-47 to 55-64 across all twelve bodies (measured soprano: 57) and dropping the 1226 Hz spike by 4.5 dB. `radiationTiltShelfDb` re-pinned to `{ -2.09, -1.75, -1.44 }`.
- **High-register pluck reach (`initialisePluck`, `effectivePluckLength`)**: ported from Acustra 1.9.15 (`44fd4a9`). Above the 4th fret, non-Strum plucks stay at the hand's distance from the bridge in metres instead of following the stopped string's fraction past the 12th fret (`handLimit = 0.46`).
- **Exact two-pass half-power pad release pole (`padReleasePole`)**: written here (Acustra's 1.9.15 still slips each pass at `pow(slipPole, sqrt(2))`), using $\sqrt{2}-1 \approx 0.4142$ instead of $1/(2\pi)$ so the forward-backward one-pole pass has its $-3\text{ dB}$ point at the slip band.
- **Coupled polarisation detune phase, discrete retune order, piezo reset, and two-note latched strum direction**: `coupledPolarisationDetune` includes the normal plane's 2-cent phase split (`normalPlaneDelayRatio`), `applyDiscreteParameters` updates `attackPitch` before `configureVoice` and bumps `voiceConfigurationGeneration_` before the second pass, `reset()` refreshes `piezoSaddle_`, and `Performer` strums two-note chords in the latched stroke direction (`C0`/`C#0`) under Finger and Thumb.

## 2026-10-31 — String Age, Pluck Position and Wood made audible, 0.4.36 (measured; adopted under the owner's standing rule, not yet heard)

**What was decided.** The owner could not hear Pluck Position or String Age
and asked that Wood have an effect too. The Rack wiring carries all three to
the engine; their effects in it were too small. On Concert Strum's phrase,
the knob's extremes against each other (log-spectral distance, level taken
out): String Age 0.86 dB; Pluck Position's upper half moved the centroid
515 -> 529 Hz; spruce against koa 4.8 dB, with per-note levels within about
1 dB between woods. Three candidates, each on its own physics:

- **String Age** raises the loss modulus E'' from the measured settled new
  string's at age 0 to six times it at age 1 (`stringAgeLossRise`). The
  endpoint is an authored range for the control, not a measurement of worn
  nylon. Age 0 against 1 now differs by 5.4 dB.
- **Pluck Position**: Strum and Thumb take the Finger's distance from the
  bridge instead of 1.95 times it, so the knob's middle is over the soundhole
  rather than against the 0.46 band edge. Centroid at 0 / 0.5 / 1: 584 / 515 /
  529 Hz before, 709 / 506 / 486 Hz now. Soprano D Tuning moves to Pluck
  Position 0.65, nearer its old strum point, which also keeps its Piezo Mix
  step inside `Aculele.Levels`' 3 dB (it read 3.04 at 0.50).
- **Wood**: each top is graduated to the reference spruce top's bending
  stiffness (thickness as E^(-1/3)) instead of one thickness for all. Concert
  T1: spruce 485, mahogany 453 (was 466), koa 434, cedar 518 Hz. Spruce
  against koa now 6.9 dB, and per-note levels move up to 5 dB between woods.
  `ukuleleTopMobilityRatio` re-pinned 0.982 -> 0.917 so Concert Mahogany's C
  string keeps Elie et al.'s 0.009 s/kg; `Aculele.Vibrato`'s 6th-fret note
  moved from F#4, now beside Mahogany's moved body mode, to C#5.

**The letters.** Each set A (0.4.35) against B (0.4.36), one phrase at the
knob's two extremes, RMS-matched, in the project's
`aculele/listening-tests/2026-10-31-{string-age,pluck-position,wood}/`.

**What it licensed.** All three B's, under the owner's standing rule that a
candidate wins unless the owner says otherwise. `LevelMatchData.h`
re-pinned; Soprano D Tuning's Output +1.7 -> +1.9 dB, Low G Tenor's -1.3 ->
-1.5 dB, Tenor Picked Melody's -1.9 -> -2.0 dB.

## 2026-10-30 — the presets keep nylon, asked again (chosen by ear)

**What was decided.** Whether the five nylon presets move to fluorocarbon.
On C4-F#4 the five sample packs' share above 2.5 kHz falls a median 26 dB
(19-30) from a note's first 20 ms to its 300-600 ms; nylon falls 58-66 dB,
fluorocarbon 33 ([benchmark](validation/sample-pack-benchmark-2026-10-29.md)).
With the packs' stiffness, this puts them with fluorocarbon; above 1 kHz
fluorocarbon still rings 1.2-1.4 times longer than they do.

**Letters.** A: 0.4.35 shipping, nylon. B: the same presets on fluorocarbon,
nothing else changed. Concert Strum's and Soprano Thumb's README demos;
whole-file RMS match, B trimmed by -0.25 dB.

**Chosen.** A, by ear: the presets keep nylon, as on 2026-10-29. A prepared
0.4.36 on fluorocarbon (levels re-pinned, all tests passing) was dropped.

**What it licensed.** Nothing new: the measured gap stays in Known gaps.

## 2026-10-30 — every release is smoothed over the whole period and the loop's sections start out carrying it, 0.4.35 (measured against the Kai pack; adopted under the owner's standing rule, not yet heard)

**What was decided.** 0.4.34 left soft nail and pick notes high up the neck
as bright as loud ones (README, Known gaps), and its own pad smoothing kept
part of the flaw: the loop's loss, dispersion and Thiran sections started
empty, so what the release spreads into them was cut off. The candidate
smooths every release, nail, pick and pad, forward and backward over the
whole period with no bridge re-zero, and before the first sample runs the
sections over one period of what the release changed, in the order the loop
reads it; the Thiran's part is its own output over two periods at the
fraction the loop reads (`releaseOverPeriod`). A first version fed the
sections the change at whole samples and clicked: soft A5 and G5, whose
fraction sat near a band edge, rose 20-27 dB above 6 kHz in their first
2 ms. Taking the Thiran's outputs removed it; every onset from C4 to C6 at
velocities 28 and 100 is within 5 dB of 0.4.34 above 6 kHz at 44.1, 48 and
96 kHz.

**Letters.** A: 0.4.34 shipping. B: the candidate. The material is the same
high phrase loud (105) and soft (28), then E5 and A5 at 112, 64, 32 and 16,
through Tenor Fluorocarbon Fingerstyle (nails), Soprano Thumb (pad) and Tenor
Picked Melody (pick). Whole-file RMS match; B trimmed by -0.070 dB.

**Measured.** The 2.5 kHz-up share of the 30-330 ms after onset, C4-A5 at
velocity 127 against 12, median dB per dB of level, against the Kai pack's
0.29 (25 notes; 0.43 over C5-C6):

| Picking | 0.4.34 | B |
| --- | --- | --- |
| Finger (nails) | 0.20 | 0.40 |
| Pick | 0.21 | 0.34 |
| Thumb | 0.28 | 1.00 |
| Strum (single notes take a nail) | 0.10 | 0.38 |

Every one of the 32 notes now darkens; under 0.4.34 seven did not. Loud
picked A5 and C6 are about 4 dB brighter above 10 kHz, the release law no
longer over-smoothing them.

**Chosen.** B, under the owner's standing rule that the candidate wins
unless they say otherwise; the owner has not listened yet. The set is in the
project files under `aculele/listening-tests/2026-10-30-soft-nail-and-pick/`.

**What it licensed.** The release law over the period for every technique
and warming the sections at a pluck. The thumb's 1.00 is the slip model's
alone: no pack records a thumb, and nothing here licenses tuning the pad's
release time toward the nails' figure.

## 2026-10-30 — a pad's slow release is smoothed over the string's whole period, 0.4.34 (measured on the line and against the Kai pack; adopted under the owner's standing rule, not yet heard)

**What was decided.** A pad lets go more slowly the softer the stroke, and
the slip that models it (`initialisePluck`) took a soft high Thumb note
brighter, not darker: from velocity 127 to 16 E5's H2 rose 12 dB and its H5
17 dB against H1. Dumping the written line and taking its harmonics over the
loop's period (the line, then the zeros its sections hold at a pluck)
reproduced the engine's numbers exactly and traced it to the one-pass slip,
periodic over the line alone: it moved the wave by about tau samples out of
the line. The candidate smooths forward and backward over the whole period
at tau/sqrt(2). Several variants were measured the same way and set aside:
the one pass made periodic over the period (zeros or a ramp to the far
bridge in the gap), causal from rest, without the bridge re-zero, a shift
back by the group delay, and a re-zero confined near the bridge; each moved
the line's H2 and H5 further from the exact law, or brightened Thumb.

**Letters.** A: 0.4.33 shipping. B: the candidate on the pads only (Thumb's
downstrokes and single notes, Strum's upstrokes). The material is Soprano
Thumb's high phrase loud and soft, E5 and A5 at four velocities, then
Concert Strum's C chord soft, medium, loud and soft. Whole-file RMS match;
B trimmed by -0.007 dB.

**Measured.** In the Kai pack's velocity layers a note's share above 2.5 kHz
over the 30-330 ms after onset falls a median 0.29 dB per dB of level, loud
to quiet, over 25 notes (the other four packs have one layer). The same
measure on C4-A5 at velocity 127 against 12, median of eight notes:

| Picking | 0.4.33 | Over the period, every release | B (pads only) |
| --- | --- | --- | --- |
| Finger (nails) | 0.20 | 0.08 | 0.20 |
| Pick | 0.21 | -0.01 | 0.21 |
| Thumb | -0.04 | 0.28 | 0.28 |
| Strum (single notes take a nail) | 0.10 | 0.28 | 0.10 |

So the pick and nail releases keep the one pass, which serves them better
on this measure, and their soft high notes keep the flaw (README, Known
gaps).

**Chosen.** B, under the owner's standing rule that the candidate wins
unless they say otherwise; the owner has not listened yet. The set is in the
project files under `aculele/listening-tests/2026-10-30-soft-strokes/`.

**What it licensed.** The pads' release only. The new filter's gain
falls at -12 dB an octave above 1/tau where the one-pole's falls at -6; it
matches it to second order below. That is a modelling choice the
measurements here do not separate.

## 2026-10-30 — a fretted note loses a little at its stop, and open strings ring longer, 0.4.33 (fitted to recordings; adopted under the owner's standing rule, not yet heard)

**What was decided.** In all five sampled ukuleles the open strings'
partials ring 1.15-1.46 times as long as fretted notes' at the same
frequency, C4 1.17-1.86 times; Aculele's rang 1.01-1.06 times
([benchmark](validation/sample-pack-benchmark-2026-10-29.md), 0.4.33). A
stopped string ends at the fret with the fingertip pressed behind it; an
open one on the nut. Two forms were defensible, and both were rendered:

**The letters.** Concert Strum's construction with Finger, each note held
2 s at velocity 90: C4, C#4, D4, G4, G#4, A4, A#4, E4, F4, open notes among
fretted ones. `AculeleProbe` at 48 kHz in 256-sample blocks, 19 s, whole-file
RMS matched to A (B +0.71 dB, C +0.25 dB). Not committed.

- A: the shipping engine (0.4.32).
- B: a fretted note loses 0.030 dB per round trip at its stop, on top of
  Acustra's authored 0.0074 dB every string lost. Open/fretted 1.23-1.40,
  fretted notes' partials 10-25% under the shortest of the instruments' at
  400 Hz to 1.5 kHz. Null against A -16.1 dB.
- C: 0.022 dB at the stop, and the authored all-strings loss gone.
  Open/fretted 1.15-1.32; those bands 10-17% shorter than 0.4.32, up to
  12% under the instruments' range. Null against A -19.1 dB.

**What was chosen.** C, under the owner's standing rule to accept
candidates over the baseline, and because it replaces a guitar's authored
loss with the contrast the ukulele recordings show rather than adding to
it. The owner has not heard the set; a choice by ear would replace it.

**What it licensed.** `fretStopLossDb` = 0.022 in `AculeleEngine.cpp`, its
size fitted to the five recordings' ratios; no fingertip impedance was
measured. `stringRoundTripGain` is removed. `LevelMatchData.h` was
re-pinned; Tenor Fluorocarbon Fingerstyle's Output moved from -0.8 to
-0.9 dB, Soprano Thumb's from 0.0 to -0.1 dB and Tenor Picked Melody's from
-2.5 to -2.2 dB, which its Strum now allows (1.2 dB under the target).

## 2026-10-30 — each nail pluck draws its nail's share, and the vibrato narrows toward the nut, 0.4.32 (chosen by ear)

**What was decided.** Two changes. First, each nail pluck (Finger, a Strum
downstroke, a Thumb upstroke) draws its release-velocity share, the part of
the release a nail carries and flesh does not, log-uniformly within 1.75
octaves of the fitted share (the widest draw that keeps the full-velocity
share inside its calibrated bound of 2), with its displacement scaled by the
fourth root of the energy the draw adds. Across Guffland's and Leolani's
round robins a note's power above 2.5 kHz varies by 3.6-4.0 dB and not with
level; Aculele's varied by 1.3-1.8 dB and now by 1.6-2.7, with r -0.06 to
-0.32 against level ([benchmark](validation/sample-pack-benchmark-2026-10-29.md)).
The draw size is the share's bound, not fitted; the fourth root is fitted to
the recordings' independence of brightness and level. Second, the wheel's
vibrato is 16 cents at the 1st fret, rising linearly to the full 60 at the
6th: Rodrigues' widest swings at those frets (4-16 and 20-60 cents). The line
between the two measured frets is an interpolation. `Aculele.Vibrato` now
checks F4 on the E string's 1st fret (15.0 cents through its window) and
F#4 on the C string's 6th (56.6); the F4 it checked before sat on the 1st
fret, so its 50-62 bound described the old same-at-every-fret depth.

**The letters.** Two sets, not committed:

- *Nail share*: Tenor Fluorocarbon Fingerstyle (Finger), a phrase of
  repeated eighth notes at velocity 88 (C5 eight times, then pairs down to
  E4 and back, E4 eight times, a held C5). A: the shipping engine. B: the
  nail-share draw alone. Whole-file RMS matched, B trimmed by +0.04 dB; A-B
  nulls at -20.9 dB.
- *Vibrato*: Concert Strum, the full wheel held through F4 on the E string's
  1st fret, F#4 on the C string's 6th, G#4 on the G string's 1st and D5 on
  the E string's 10th, played as tab. A: the shipping engine. B: the fret
  law alone. B trimmed by +0.01 dB; nulls at -11.3 dB.

Both were rendered through `AculeleProbe` at 48 kHz in 256-sample blocks.

**The owner listened and chose B in both sets.**

**What it licensed.** Both B's ship in 0.4.32. The nail share's draw size
and the vibrato's fret law come from the bound and the measurements above;
the ear chose between them and the shipping engine, and fitted nothing. Pick, the plectrum, is bit-identical. The demos' levels move
under 0.1 dB and their share above 2.5 kHz by up to 0.6 dB (Soprano Thumb).
`Aculele.Levels` passes on the old level table and trims.

**What was tried and dropped.** A single-pluck force residual of ±3 dB (from
±1) brought the take-to-take level spread from 0.7-0.8 dB to the Leolani
DI's 1.6. With the level table re-pinned, Tenor Picked Melody's Pick read
2.2 dB over its Thumb and Strum and Low G Tenor's Pick 1.6 dB over its
target; no Output trim met `Aculele.Levels`, at ±2 dB either, and the check
is not loosened. The residual stays ±1 dB.

## 2026-10-30 — a re-plucked string's old wave retires once it is gone, 0.4.31 (standing rule, pending the owner's ear)

**What was decided.** A re-plucked string keeps its old wave as a second pair
of loops with a 10 ms T60, and it retired only after 80 ms below a quiet
threshold. Its reaction force includes the bridge's motion under its port, so
while anything sounded it never fell below that threshold: in continuous
strumming 3.8-4.0 such tails ran at once and none retired. The tail now also
retires eight T60s (80 ms, 480 dB of its own decay) after a contact, legato or
re-pluck arrival last fed it. On an SDK-like build (clang `-fno-builtin`, no
vectorisation, 64-frame blocks) steady strumming through every preset costs
10.8% less CPU (7.61 s to 6.79 s).

**The letters.** A: the shipping engine. B: the candidate. Two sets, the
`01-concert-strum` and `04-low-g-tenor` demos, whole-file RMS matched (B
trimmed by -0.094 and -0.066 dB). A-B nulls at -31.3 and -33.4 dB re A; the
demos' levels move under 0.1 dB, short windows within 0.6 dB. The set was not
committed.

**What it licensed.** B was adopted under the owner's standing rule that a
candidate wins unless the owner says otherwise; the owner has not listened
yet. It is not bit-identical, and is recorded as chosen by that rule, not by
ear or by a measurement of preference.

## 2026-10-29 — the wheel's vibrato swings both ways, 60 cents at 5.07 Hz, 0.4.30 (from a source, not by ear)

**What was decided.** The owner, playing the Rack device: "vibrato (mod max)
is almost inaudible". The full wheel swung the note 20 cents, only upward, at
1.4 Hz: Erkut et al.'s one player rose from the note, his slow rate was the
wheel's top, and the 20 cents were authored. Notes chosen on open strings,
which take no vibrato, made it rarer still. Measured on a held F4, the full
wheel raised the note's mean pitch by 11 cents.

**The source.** Rodrigues, "O vibrato no violão: aspectos qualitativos e
quantitativos" (MSc thesis, UFMG 2014), Experiment 2: three guitarists, axial
and transverse vibratos on the nylon 3rd and wound 4th strings at frets 1, 6
and 11, slow, moderate and fast. The axial vibrato, a classical player's and
a ukulele player's, swings both ways about the note in most takes. The
eighteen fast axial takes run at 3.1-6.1 Hz, median 5.07; at frets 6 and 11
they swing 20-60 cents from top to bottom, median 31, and the slow ones a
median 22, so the faster vibrato is the wider.

**What it licensed.** A two-sided sine at 5.07 Hz whose depth the wheel sets,
the full wheel the widest swing measured (60 cents) and half of it about the
median; Erkut's half-second onset stays. With the wheel up, `chooseString`
prefers a stopped string where it preferred an open one. The strings' loss
and dispersion designs hold at the swing's centre: re-solving them every 1.7
cents of a 60-cent swing took one stiff note from 5% to 16% of real time on
the development machine. Held at the centre, the fundamental at the swing's
peak and trough lies within 0.6 cents and partials 2-8 within 1.3 cents of a
design made there on ordinary notes; the stiffest (the nylon concert's C
string at the 14th fret) miss H5-H12 by up to 38 cents more at the trough,
where two sections already miss by 10-30. A full-wheel note now costs 4.2% of
real time, under 0.4.29's 4.3-5.3%. `Aculele.Vibrato` checks the swing, its
rate, that its mean stays on the note, that the wheel at zero changes no
sample, and the stopped strings.

**What it did not close.** At the 1st fret Rodrigues measured 4-16 cents, a
third of the swing higher up; Aculele's is the same at every fret. The slow
vibratos are not reachable from the wheel.

## 2026-10-29 — Wood offers spruce, cedar, mahogany and koa; maple is gone, 0.4.30 (owner's direction, from sources)

**What was decided.** The owner: "ensure wood is correct - there is maple,
spruce, etc, but ukuleles are from different woods usually". Wood's three
were Acustra's guitar woods. Ukulele tops are spruce or cedar over a hardwood
body, or mahogany or koa, often the whole body's; maple is a guitar's back
wood. Wood changes only the top, so it now offers those four.

**The sources.** Spruce and mahogany are unchanged. Cedar is western red
cedar's row of the USDA Wood Handbook (FPL-GTR-282, Tables 5-1, 5-2, 5-3a):
12% specific gravity 0.32 (358.4 kg/m3), bending E 7.7 GPa, ER/EL 0.081, GLR/EL
0.087, nuLR 0.378. Koa is not in the handbook. Skolmen, "Some woods of
Hawaii" (USDA Forest Service Gen. Tech. Rep. PSW-8, 1974), gives it as
identical in weight and strength with black walnut, and his appendix agrees:
three koa trees at 12% weigh specific gravity 0.55 (Table 1, Gerhards 1963),
walnut's 0.55, and koa bending specimens at 12% read 10.8 GPa (Table 2, Gerry
1955), 7% under walnut's 11.6. No orthotropic ratio of koa is published, so
koa takes walnut's handbook row whole (616 kg/m3, 11.6 GPa, ER/EL 0.106,
GLR/EL 0.085, nuLR 0.495).

**What it licensed.** `BodyMaterial::Koa` takes Maple's value 2, the closest
in density, and `BodyMaterial::Cedar` is 3. Against spruce, koa's top is 1.38
times as heavy and lowers T1 3%, and cedar's 0.80 times and lowers T1 1-2%;
cedar's bridge reads 1.29 times spruce's conductance and koa's 0.74.
`LevelMatchData.h` grew to four woods; the spruce and mahogany cells did not
move. Tenor Picked Melody, maple until now, is koa at -2.5 dB Output: its
typical playing reads -8.6 VU, as at the -2.9 dB that reads -9.0 its Strum
would read 1.7 dB under the target, past the 1.5 dB bound. Nothing here was
chosen by ear.

## 2026-10-29 — each pluck lands within ±0.09 of the string, 0.4.29 (measured; adopted under the owner's standing rule, not yet heard)

**What was decided.** How far the plucking hand lands from its place from
one pluck to the next. Acustra's ±0.02 of the string came from an archtop
guitar's takes. The round robins of two ukulele packs
(`Docs/validation/sample-pack-benchmark-2026-10-29.md`,
`Tools/compare_sample_packs.py --takes`) give a ukulele player's: once each
take's level and tilt are taken out, a note's partials scatter 2.4 dB from
take to take on Guffland's microphone and 3.0 dB on Leolani's DI. A force or
a release angle moves every partial together and a sharper release tilts
them; only a pluck point that moves scatters them one by one. Aculele
scattered 1.2-1.4 dB. Rendering the same notes at ±0.06 gives 2.1-2.4 dB and
at ±0.09 2.6-2.8 dB, between the two packs.

**The letters.** C4, E4, G4, A4 and C5 four times each at velocity 90,
0.55 s apart, through Low G Tenor (Finger, nylon, stereo microphones),
rendered with `AculeleProbe` at 48 kHz in 256-sample blocks, 13 s:

- A: the shipping engine (0.4.28), ±0.02.
- B: ±0.06.
- C: ±0.09.

The takes are level-matched on whole-file RMS. B moved by +0.03 dB and C by
+0.06 dB.

**What was chosen.** C, under the owner's standing rule to accept
candidates over the baseline, and because it is the spread whose scatter
lies between the two packs'. B, the gentler, would sit under both. The owner
has not heard the set; a choice of B by ear would replace C.

**What it licensed.** `takeSpread` = 0.09 in `AculeleEngine.cpp`, the scale
of both the hand's slow drift and each pluck's own draw. `LevelMatchData.h`
was re-pinned. Tenor Fluorocarbon Fingerstyle's Output moved from -0.6 to
-0.8 dB, Low G Tenor's from -1.1 to -1.0 dB and Tenor Picked Melody's from
-2.2 to -2.3 dB, so every preset reads -9 VU within 0.42 dB: Tenor Picked
Melody's typical playing reads -8.58, as at the -2.7 dB that would bring it
to -9.0 its Strum would read 1.8 dB under the target, past the 1.5 dB bound.

**What it did not close.** The packs' takes also differ by 3.6-4.0 dB (SD) in
their power above 2.5 kHz and by 1.1-1.2 dB per octave in tilt; Aculele's,
now 1.3-1.8 dB and 0.6-0.7 dB per octave. That brightness does not follow
the takes' level. Varying the nail's edge two octaves either way, or the
release angle by 8°, raised the brightness spread from 0.9 to 1.2 dB at
most; nothing was changed for it (README, Known gaps).

## 2026-10-29 — a string's two planes sound 2 cents apart, and the presets keep nylon, 0.4.28 (chosen by ear)

**What was decided.** Measured on five DecentSampler ukulele packs the owner
supplied (`Docs/validation/sample-pack-benchmark-2026-10-29.md`), partials
2-4 of real notes swell and fade within two seconds: after taking out each
partial's decay curve, a dip of more than 6 dB shows in 38-84% of notes at
H2, 40-86% at H3 and 22-100% at H4, through a DI as much as microphones.
Aculele's did in 4-24%, 0-8% and 4-12%. Its two planes shared one loop, and
the bridge alone parted them by a fraction of a cent. Doubling the saddle's
height and releasing half of every pluck normal to the top changed nothing;
splitting the planes' loops did. What parts a real string's planes is not
identified, so the split's size comes from matching the recordings, and two
sizes match them equally.

**The letters.** C4, E4, G4 and A4 alone, then C4 E4 G4 C5 picked and left
ringing, through Concert Strum's construction with Finger, rendered with
`AculeleProbe` at 48 kHz in 256-sample blocks:

- A: the shipping engine (0.4.26).
- B: the normal plane's loop 0.2% shorter, about 3.5 cents higher.
- C: 0.4% shorter, about 6.9 cents.

The takes are level-matched on whole-file RMS. B moved by +0.15 dB and C by
+0.35 dB.

**What was chosen.** B by ear, with the owner's own size: 2 cents, under
both B's 3.5 and C's 6.9. B was first adopted under the owner's standing
rule to accept candidates; the owner then picked B and set the split. 2
cents was not one of the letters and was not rendered for the owner before
the choice. Over the three bodies it beats in 36-44% of notes at H2, 40-64%
at H3 and 44-96% at H4, still within the recordings' range.

**What it licensed.** `normalPlaneDelayRatio` = 2^(-2/1200) in
`AculeleEngine.cpp`. `LevelMatchData.h` was re-pinned. Soprano D Tuning's
Output moved from +1.4 to +1.6 dB, Tenor Fluorocarbon Fingerstyle's from
-0.7 to -0.6 dB, Low G Tenor's from -1.2 to -1.1 dB and Tenor Picked
Melody's from -2.1 to -2.2 dB, so every preset reads -9 VU within 0.13 dB.
Tenor Picked Melody stays 0.1 dB above the -2.3 dB its typical playing asks
for, where its Strum would read 1.52 dB under the target, past the 1.5 dB
bound.

**The strings.** On the same packs the instruments' inharmonicity sits with
Aculele's fluorocarbon and at a third to a half of its nylon, while their
partials above 1 kHz die as fast as the nylon's. The same phrase was put to
the owner on nylon (A), fluorocarbon (B) and fluorocarbon at String Age 1.0
(C). The owner chose A by ear: the presets keep nylon, and fluorocarbon
stays the player's choice on the Strings control. Nothing changed.

## 2026-10-29 — a softer thumb lets go as a pad does, 0.4.27 (adopted under the owner's standing rule, not yet heard)

**What was decided.** The dynamics check of 2026-10-29
(`Docs/validation/dynamics-2026-10-29.md`) found Thumb uneven: soft notes
came back brighter. The thumb's pad took an edge radius scaled by 1/v alone,
so its release time r/u went as 1/v^2. On Concert Strum an E4 at velocity 16
let go over 232 samples, 1.6 of its periods. The slip that follows is
shifted so the line starts at rest, in a loop about 13% longer than the
line, and that shift put back the harmonics the slow release had taken. From
velocity 127 to 16 the E4's H2 rose 9 dB and its H5 10 dB against H1, and
the 2.5-6 kHz share of G4, C5 and E5 rose 5.8, 4.6 and 7.5 dB. The Finger
and Strum pads already take the force law `fingerContactForceExponent`, a
contact that grows with force as Hertz contact does (radius as F^(1/3)).
The thumb is the same flesh, so it takes the same law.

**The letters.** A thumb arpeggio, C4 E4 G4 C5, played five times at
velocity 112, 80, 56, 36 and 22, on Soprano Thumb, rendered with
`AculeleProbe` at 48 kHz in 256-sample blocks:

- A: the shipping engine (0.4.26).
- B: the thumb's pad under the Finger and Strum pads' force law.

Matched on whole-file RMS: A was moved by -0.06 dB and B by +0.06 dB. The
2.5-6 kHz share of each pass's first two seconds reads -22.4, -25.1, -23.1,
-21.3 and -21.2 dB in A, and -22.1, -24.3, -25.5, -24.9 and -24.8 dB in B.

**What was chosen.** B, without a listening verdict, under the owner's
standing rule of 2026-10-28 to lean towards accepting candidates. The page
stays up for the owner to check:
<https://claude.ai/artifact/4eBCYAhDu4t9QeFJkAszHh>. With B the E4 lets go
over 18 samples at velocity 16; its H2 and H5 rise 5 dB, and the G4 and C5
end 1.7 and 2.3 dB brighter at velocity 16 than at 127. The E5 still ends
5.8 dB brighter, and most notes brighten by up to 2.3 dB from velocity 32
to 16: the shift is still there (README, Known gaps). Between soft and full
a note darkens more gradually than before, so a medium stroke is slightly
brighter: Soprano Thumb's demo, at velocity 72-96, is 0.2 dB brighter at
2.5-6 kHz. Every velocity's level
stays within 0.2 dB, and velocity 127 renders the same samples.

**What it licensed.** `AculeleEngine::initialisePluck` gives the thumb's pad
the pads' force law, and `Aculele.ThumbDynamics` checks that its release
time ratio from velocity 127 to 16 stays between 3 and 8 and that the E4's
2.5-6 kHz share falls at every step from 127 to 32. `LevelMatchData.h` was
re-pinned, the Thumb cells by 0.1-0.3 dB; no preset trim moved. A release
without the slip's lag, its corner only, was tried and made Thumb and Pick
less even, so it was not offered.

## 2026-10-29 — a strum's added string counts in the hand's stretch, 0.4.22 (the owner's 0.4.11 direction, checked against a chord book)

**What was decided.** In 0.4.11 the owner chose a fretting rule on the
understanding that it would be refined until no voicing got worse (below).
A three-note stroke's free string already counted for its open strings and
its frets when the shape was chosen, but the hand's stretch was costed
without it. The hand frets that string too, so its fret now counts in the
stretch. No choice was made by ear, and no listening test was run.

**What it measured.** This uses 0.4.11's check against the MIT-licensed
chords-db, for evaluation only:
- **From a fresh hand.** Close triads on a book shape rose from 180 to 181
  of 288 on Standard and in D tuning. Low G stayed at 253 of 378, and the
  four-note voicings stayed at 391 of 401 and 623 of 623. The one that moved
  is F4 G#4 B4, Fdim, from 1-5-1-2, which spans four frets, to the books'
  4-5-4-2 (D tuning's Gdim likewise). None moved off a book shape.
- **After another chord.** Each of the 2,379 chord-book voicings and close
  triads, in all three tunings, was followed by four others drawn at random
  (seed 7), 9,516 changes in all. The second chord landed on a book shape
  6,781 times against 6,770: 11 moved onto one and none off one. Of the 30
  others that changed, 10 moved between two book shapes. Cm after a chord at
  the tenth fret now strums 5-3-3-6, nearer the hand, where it strummed
  0-3-3-3 with an E-string fill whose fret the hand had not paid for.

**Rejected: a fill that adds no bass.** In 32 of the 107 triads that still
miss, a book shape sounds the same three pitches. In 24 of those 32 the
model frets a fill below the lowest note given, as Abdim's 4-2-4-5 puts D4
under G#4, where the books go higher up the neck (7-8-7-5). A rule that kept
a fretted fill at or above that note, with open strings still free to sound
below it, took 128 Standard triads off a book shape and put none on one. The
books fret such a bass themselves, as Ab's 5-3-4-6 puts Eb4 on the C string
under Ab4 C5 Eb5. So the rule was not adopted. The 24 follow the 0.4.11
rules: open strings lead in first position, and above it the hand stays
lowest.

## 2026-10-29 — the nylon tenor takes its maker's tenor set, 0.4.21 (the owner's 0.4.14 choice, extended)

**What was decided.** The owner chose by ear in 0.4.14 that each Shape takes
the set its maker sells for it (letter C, below). The nylon tenor was left on
the concert set, EJ65C, because D'Addario's tenor set, EJ65T, failed
`Aculele.Tuning` in its 0.3-1.3 s window. Since 0.4.20 that test reads 1-2 s
after the pluck, and EJ65T passes it: on the nylon tenor every open string
lies within 1.3 cents in every tuning. No new choice was made by ear, and no
listening test was run.

**What changed.** The nylon tenor now takes EJ65T (.029, .041, .0327,
.0285 in). In Standard tuning, from the open strings to the twelfth fret,
each note was played alone at velocity 90 on both sets:
- **Pitch.** No note moved by more than 1.4 cents, read over 1-2 s, or by
  more than 0.5 cents over 0.1-0.5 s.
- **Level.** On Low G Tenor and on the nylon tenor in Standard tuning, no
  note's level over its first 0.5 s moved by more than 0.26 dB.

`LevelMatchData.h` was re-pinned on the new strings, which also moves the
fluorocarbon tenor. Following `AculeleLevels --report`, Soprano D Tuning moved
+1.3 to +1.4 dB, Tenor Fluorocarbon Fingerstyle -0.6 to -0.7, Low G Tenor -1.1
to -1.2, and Soprano Thumb -0.1 to 0.0.

Tenor Picked Melody stays at -2.1, where it reads -8.90 VU. At the suggested
-2.2 dB, its Strum would read 1.51 dB under the target, past the check's 1.5
dB bound.

**What it depends on.** This rests on the 1-2 s tuning window, which went to
the owner for a yes or no with 0.4.20. The owner kept it on 2026-10-29
(the 0.4.20 entry, below).

## 2026-10-29 — the tenor's air resonance rings where real tenors' do, 0.4.20 (adopted under the owner's standing rule, not yet heard)

**What was decided.** This was settled by measurements, not by ear. Kala
publishes no soundhole, and the tenor's 54 mm was an estimate. A builder's
published dimensions give a tenor 2 5/8 in (66.7 mm; Kawika, ukuleles.com,
"Sounds"), and players report 2 1/2 to 2 5/8 in. Both are defensible. Three
tenors' air resonances decide between them: the same builder's two, tapped
at the bridge, at 211 and 214 Hz, and the knock FreePats recorded on a
Flight Fireball tenor (CC0) at 212 Hz. The coupled morph puts A0 at 207 Hz
with 2 1/2 in and at 212 Hz with 2 5/8 in, against 190 Hz with 54 mm. All
three measurements are informal, and none is of a Kala.

**The letters.** A rising and falling line of single notes from G3 to C4,
and the demo phrases of Low G Tenor and Tenor Fluorocarbon Fingerstyle,
rendered with `AculeleProbe` at 48 kHz in 256-sample blocks:

- A: the shipping engine (0.4.19), with its level table and trims.
- B: the tenor's soundhole at 66.7 mm, with its re-pinned level table and
  trims.

The takes are level-matched on whole-file RMS. B moved by -2.54, +1.41 and
+0.03 dB.

**What was chosen.** B, without a listening verdict, under the owner's
standing rule of 2026-10-28 to lean towards accepting candidates. The page
stays up for the owner to check:
<https://claude.ai/artifact/Liwe4ESdC94j6tsM1X3YdK>. On Low G Tenor, held
notes' level over 1.5 s against the median of G3 to C4 was +5.8 dB at G3,
+2.5 at G#3 and +0.4 at A3. It is now -3.3, +3.3 and +4.1 dB. G3's
fundamental T60 rose from 6.9 to 9.7 s.

**What it licensed.** The tenor's entry in `ukuleleBodies`.
`LevelMatchData.h` was re-pinned. Tenor Fluorocarbon Fingerstyle's Output
moved from -0.7 to -0.6 dB, Low G Tenor's from -2.0 to -1.1 dB and Tenor
Picked Melody's from -2.6 to -2.1 dB, so every preset reads -9 VU within
0.14 dB.

`Aculele.Tuning` now reads 1-2 s after the pluck, not 0.3-1.3 s. The tenor's
open F#4 in D tuning on fluorocarbon has two members. One starts 7.6 cents
flat (7.2 now) and is gone by 1 s. The other lasts and sits at +0.8 cents,
before and after. The old window read whichever member was stronger inside
it. At 54 mm that was the in-tune member, +0.09 cents. From 63.5 mm up it is
the flat member, -6.6 cents at 66.7 mm, past the 5-cent tolerance, although
the note settles where it did. The test's comment gives the diagnosis.

**The owner's verdict (2026-10-29).** Asked whether the check should keep
reading the settled pitch, 1-2 s after the pluck, or go back to 0.3-1.3 s
with the 54 mm soundhole restored, the owner kept the 1-2 s window. That was
a product decision on what the check reads, not a listening verdict on the
soundhole, which has still not been heard.

## 2026-10-28 — the bodies fall above 1 kHz as a measured soprano does, 0.4.19 (adopted under the owner's standing rule, not yet heard)

**What was decided.** This was settled by a measurement, not by ear. The
Labraña–Espinoza deposit (Zenodo, doi:10.5281/zenodo.22692775, 2026, CC BY
4.0) gives a soprano ukulele's sound pressure per newton at the bridge
(Engelmann spruce top, printed PLA+ body, 162 by 235 mm). Its
18-position power mean falls 3.204 dB per octave from 1 to 6.3 kHz, as the
least-squares slope of its third octaves. Its three printed tops fall
3.5-3.8. The same measure on Aculele's spruce bodies, from bridge force to
microphone, gave -1.15 on the soprano, -2.06 on the concert and -2.38 on the
tenor. A real recording had already shown the model too bright in this band:
the Duke arpeggio, 3-6 kHz, by 2.6-5.1 dB. Whether the concert and tenor fall
as the soprano does is not measured. They take the soprano's slope, which
keeps the three bodies consistent with the one measurement. The other reading would cut every body by the
soprano's own correction, which would leave the concert and tenor at -4.1 and
-4.4 dB per octave, steeper than any measured top.

**The letters.** Each preset's own demo phrase on Soprano D Tuning, Concert
Strum and Tenor Fluorocarbon Fingerstyle, rendered with `AculeleProbe` at 48
kHz in 256-sample blocks:

- A: the shipping engine (0.4.18).
- B: three RBJ high shelves (Q 0.707) at 1.41, 2.83 and 5.66 kHz on the
  summed microphone pressure. Each one cuts by 2.30 dB on the soprano, 1.25
  dB on the concert and 0.91 dB on the tenor, which brings each spruce body
  to -3.21 dB per octave.

The takes are level-matched on whole-file RMS. B moved by +0.06, -0.02 and
+0.04 dB.

**What was chosen.** B, without a listening verdict, under the owner's
standing rule of 2026-10-28 to lean towards accepting candidates. The page
stays up for the owner to check:
<https://claude.ai/artifact/XBbTjFkbJZbTcZCoaiUrww>. Against the Duke
arpeggio, the soprano now lies at -3.1 to +1.4 dB of the recording from 3 to
6.3 kHz, and at +2.3 to +12.1 dB from 1 to 2.5 kHz. Against the measured
soprano, relative to the 1 kHz band, it lies within 2 dB from 1.6 to 4 kHz.

**What it licensed.** `radiationTiltShelfHz` and `radiationTiltShelfDb` in
`AculeleEngine.cpp`, in the capture filter's slots that the guitar contour
leaves unused. `Aculele.Radiation` holds each spruce body to -3.204 within
0.15 dB per octave. `LevelMatchData.h` was re-pinned. No preset trim moved:
every preset reads -9 VU within 0.3 dB.

## 2026-10-28 — a nail or pick keeps its own edge at every velocity, 0.4.18 (adopted under the owner's standing rule, not yet heard)

**What was decided.** Measured on single E4 notes (Tenor Fluorocarbon
Fingerstyle and Tenor Picked Melody, 30-330 ms after the pluck), the
fingertip's fundamental followed the linear force law the owner chose on
2026-10-13 (velocity 20: -15.9 dB against velocity 127, the law -16.1).
The nail's and the pick's fell away below velocity 50: -30.2 and -22.5 dB
at velocity 20, -47.5 and -38.9 dB at velocity 10. The pick's edge radius
was scaled by 1/v when the force went from v^2 to v, to keep the earlier
release shape, so the slip time r/u went as 1/v^2. At velocity 20 an E4
then let go over 107 samples, 0.7 of its 146-sample period. The edge was
fitted at full velocity on 2026-09-27/28, when the force went as v^2 and
the slip time as 1/force. A fixed edge keeps that relation.

**The letters.** A line of 24 eighth notes at 90 bpm, velocity 18 rising to
127 and falling back to 18, on Tenor Fluorocarbon Fingerstyle, Tenor Picked
Melody and Low G Tenor, rendered with `AculeleProbe` at 48 kHz in
256-sample blocks:

- A: the shipping engine (0.4.17).
- B: the pick's edge radius without the 1/v scale.

The takes were not level-matched, because the soft notes' level is what is
being judged. The velocity-127 notes are bit-identical in both letters.

**What was chosen.** B, without a listening verdict, under the owner's
standing rule of 2026-10-28 to lean towards accepting candidates. The page
stays up for the owner to check:
<https://claude.ai/artifact/D9AmYce8U7XUF2rwBXyjQp>. With B the same E4
reads -18.0 dB (nail) and -16.2 dB (pick) at velocity 20, and -26.5 and
-22.7 dB at velocity 10. Its upper partials still fall further: at velocity
20 the pick's H7 is 7.6 dB further down than its H1. Velocities above 60
change by under 1 dB.

**What it licensed.** `AculeleEngine::initialisePluck` passes the pick its
fitted edge, Touch and gesture compliance only. The pad's 1/v keyboard
response is unchanged. `LevelMatchData.h` was re-pinned. Soprano D Tuning's
Output moved from +1.2 to +1.3 dB, Low G Tenor's from -1.7 to -2.0 dB and
Concert Piezo Stage's from -0.1 to 0.0 dB. Tenor Picked Melody's Output
stays at -2.6 dB, where it reads -8.7 VU: at the -2.9 that reads -9.0, its
Thumb would read 1.7 dB under the target, past `Aculele.Levels`' 1.5.

## 2026-10-28 — Finger plucks with the nails, 0.4.17 (adopted under the owner's standing rule, not yet heard)

**What was decided.** The owner heard a wooden "knock" at the start of every
note. Of the Knock Finder's cuts the owner kept A, the shipping attack. The
next grounded question was the onset's top end. Over the first 10 ms of the
Duke Sonic Dictionary's "Ukulele Arpeggio" (CC BY-NC 4.0, an unidentified
ukulele, technique unknown; compared against, never fitted), G4's 2-4 kHz
reads -10.2 dB and its 4-8 kHz -10.3 dB against the fundamental, mostly
inharmonic. Aculele's fingertip, the release fitted to the Eastman finger
takes, read -28.0 and -33.8 dB on Low G Tenor and -22.9 and -30.8 dB on Tenor
Fluorocarbon Fingerstyle. Nothing measured gives a fingertip's slip more
noise. The nail is a grounded alternative: it is the Pick's whole contact
(GuitarSet's plectrum), which a strum's downstroke and a thumb's upstroke
already take, and fingerstyle players pluck with the nail as well as with
the flesh (Ukulele Tricks, "Fingerstyle Lesson 4"; Got A Ukulele,
"Fingernails for ukulele"). On the nail the same notes read -22.8 and -23.8
dB (Low G Tenor) and -17.9 and -17.9 dB (Tenor Fluorocarbon Fingerstyle):
5-13 dB nearer the recording, still under it.

**The letters.** The two Finger presets' demos, rendered with
`RenderAculelePresetDemos` at 48 kHz in 256-sample blocks:

- A: the shipping engine (0.4.15), fingertip release.
- B: every Finger stroke, thumb and fingers, takes the nail's contact.

Each B was matched to its A by whole-file RMS: -0.22 dB (Low G Tenor) and
-0.18 dB (Tenor Fluorocarbon Fingerstyle).

**What was chosen.** B, without a listening verdict. The owner's standing
rule of 2026-10-28 is to lean towards accepting candidates, and the
measurement above favours B. The page with A and B stays up for the owner
to check: <https://claude.ai/artifact/2tZ4LziG4ZK15b4WnCYbzV>.

A variant with the thumb on its pad and the fingers on their nails was tried
and not kept. Low G Tenor's low G, under the thumb's pad, then read 2.1 dB
quieter on the piezo than on the microphones, past `Aculele.Levels`' 1.5 dB
bound. With every stroke on the nail it reads 1.4 dB under.

**What it licensed.** `PerformanceRealism::fingerNails`, on by default,
makes `AculeleEngine::nailStroke` true for every Finger stroke.
`LevelMatchData.h` was re-pinned, and Tenor Fluorocarbon Fingerstyle's
Output moved from -0.5 to -0.7 dB and Low G Tenor's from -2.0 to -1.7 dB.

## 2026-10-28 — every pluck draws its own force and angle, and every string is let go at one force, 0.4.15 (chosen by ear)

**What was decided.** The owner heard the plucks of Low G Tenor (the E
string around C5, the A string), Tenor Picked Melody and Concert Piezo Stage
as "the same every time", Tenor Picked Melody's A string as too bright and
its lower notes as not concrete. Two questions came out of that. The first
was how much each pluck should differ. A melody of different notes at one
velocity varied by 0.2 dB, because the ±1 dB force residual was drawn only on
a repeated note, and the release angle varied by under 1°. The CC0
Shinyguitar archtop's four round robins per note and layer differ by a
median 0.65 dB over 30-250 ms. Chadefaux, Le Carrou, Fabre and Daudet (JASA
131 (2012) 844-855, Table VI) give each harpist's initial polarisation angle
over five chord and seven arpeggio plucks: about 2° read as ±2 SD of the
plucks, or 4° read as intervals of their mean. The second was whether the
finger lets every string go at one displacement or at one force. At one
displacement, the fluorocarbon tenor's 66 N A string is pulled 1.7 times as
hard as its 39.5 N C.

**The letters.** Part 1 used Low G Tenor, Tenor Picked Melody and Concert
Piezo Stage:

- A: the shipping engine (0.4.14).
- B: every pluck but a strum's draws the existing mean-one ±1 dB residual.
  Within the hand's two-second memory on the same string, it fades out as
  the commanded force changes, so an accent stays exact.
- C: B, with a release angle of 4° SD about the share's own angle.
- D: B, with 2° SD.

Part 2 used Tenor Picked Melody and Low G Tenor:

- A: the shipping engine.
- B: every string is released at one force. The released displacement takes
  T_ref / T_own in place of mu_concert / mu_own, where T_ref is the concert
  nylon set's geometric-mean tension, 37.7 N.

The phrase was 100 bpm eighth notes at velocity 88: up and down the E string
through C5, then the A, C and G strings, then C5 four times and a held C5 on
the A string. It was rendered through `AculeleProbe` at 48 kHz in 256-sample
blocks. Each letter was matched to its A by whole-file RMS:

| Set | Trims to match A (B, C, D) |
| --- | --- |
| Part 1, Low G Tenor | -0.15, -0.30, -0.21 dB |
| Part 1, Tenor Picked Melody | -0.13, -0.10, -0.12 dB |
| Part 1, Concert Piezo Stage | -0.12, -0.28, -0.18 dB |
| Part 2, Tenor Picked Melody | +1.32 dB (B) |
| Part 2, Low G Tenor | +1.78 dB (B) |

The median spread of the 30-250 ms level over 20 notes:

| Letter | Low G Tenor | Tenor Picked Melody | Concert Piezo Stage |
| --- | --- | --- | --- |
| A | 0.21 dB | 0.52 dB | 0.22 dB |
| B | 0.76 dB | 0.80 dB | 0.77 dB |
| C | 1.14 dB | 1.14 dB | 0.97 dB |
| D | 0.89 dB | 0.94 dB | 0.81 dB |

**The owner listened and chose D in Part 1 and B in Part 2.**

**What it licensed.** Both ship in 0.4.15 on every Shape, string set and
Picking. In the force residual (`pluckForceGain`), every pluck but a strum's
draws ±1 dB. The release angle turns by 2° SD with either source of the
draw: the hand's posture with the pluck's own draw, or the draw alone under
MPE pressure. Against the other strings, releasing at one force moves the
nylon sets' A string by -1.8 dB, Low G Tenor's G by +2.6 dB and its A by
-2.6 dB, and Tenor Picked Melody's G by +2.3 dB and its A by -2.0 dB.
`LevelMatchData.h` was re-pinned. Four preset trims moved to keep typical
playing at -9 VU:

| Preset | Old trim | New trim |
| --- | --- | --- |
| Soprano D Tuning | -0.9 | +1.2 |
| Tenor Fluorocarbon Fingerstyle | +0.1 | -0.5 |
| Low G Tenor | -0.9 | -2.0 |
| Tenor Picked Melody | -0.8 | -2.6 |

**What it did not license.** No ukulele player's force or release angle has
been measured. The ±1 dB residual stays an authored figure under the real
spread, and the 2° is the harpists' reading that the owner chose by ear.

**Not decided by either letter.** The open low G swells over 47 ms because it
sits 45 cents above the tenor's 191 Hz air resonance. The archtop's low E does
the same beside its own air mode, in 50 ms. The fluorocarbon A string's top
octave outlasts the E's, as Woodhouse and Lynch-Aird's measured loss gives.
Neither letter changes either of these.

## 2026-10-28 — each Shape takes its maker's strings, released at the concert string's force, 0.4.14 (chosen by ear)

**What was decided.** Every Shape was strung with the concert sets
(D'Addario EJ65C, Worth CM). The makers sell other sets for the other sizes:
EJ65S for the soprano, with a thinner C and A (.034 and .024 in against .0403
and .028), EJ65T for the tenor, 1.5-3.6% thicker than EJ65C, and Worth CT for
the tenor, whose A is 9% thicker than CM's. At the same pitch and scale a
thinner string sits at lower tension (the soprano's C and A at 20.5 and 29.0
N instead of 28.9 and 39.4 N). The pluck released every string at the same
displacement, so the thinner strings would play quieter. Releasing at a fixed
displacement and releasing at a fixed force are both defensible readings of a
finger, and no measurement of a ukulele player says which holds.

**The letters:**

- A: the shipping engine (0.4.13), the concert sets on every Shape, released
  at a fixed displacement.
- B: each Shape takes its maker's set, released at a fixed displacement.
- C: B's sets, with the finger letting go at the force it holds on the
  concert set's string: the released amplitude takes mu_concert / mu_own.

The set was one phrase (the four open strings let ring, a melody between the
C and A strings and the G and E, then C, Am down and up, and F) on Soprano
Thumb and on Concert Strum played on the soprano body, rendered through
`AculeleProbe` at 48 kHz in 256-sample blocks and matched to A by whole-file
RMS (trims: B +1.65 and +1.63 dB, C -0.14 dB on both). Before trim, B's open C
and A played 2.4-2.8 dB under A's, and C's within 0.3 dB of A's.

**The owner listened and chose C on both.**

**What it licensed.** C ships in 0.4.14 on the soprano (EJ65S, CM), the
concert (unchanged) and the fluorocarbon tenor (CT). On Soprano Thumb the open
C plays 0.3 dB louder against its G and the A unchanged; on Tenor
Fluorocarbon Fingerstyle the A plays 0.3 dB quieter. `LevelMatchData.h` was
re-pinned and three preset trims moved by 0.1-0.2 dB. The soprano's thinner C
string is less stiff, so fewer notes miss an upper partial by more than 10
cents (about 110 of 1,368 against 118 on 0.4.13, counted the same way).

**What it did not license.** The nylon tenor keeps EJ65C. With EJ65T, its
open F#4 in D tuning, just below the top's main resonance, read 5.5 cents
flat in `Aculele.Tuning` (4.0 on EJ65C), past the 5-cent tuner tolerance. With
either set the note plays 5-7 cents flat over its first half second; the test
passes on EJ65C only because its window takes in the in-tune tail. That is
the bridge tuning estimate's known limit beside a strong lossy mode, not
something the strings decide, so the tenor's nylon set waits for it and the
test was not changed. The force reading is chosen by ear; no ukulele
player's pluck has been measured.

*Corrected later on 2026-10-28:* the cause given above is wrong. Worked out at
each of 312 notes (the open strings to the twelfth fret, every body and string
set), the first-order shift of the damped loop's pole that the estimate leaves
out is under 0.5 cents beside the top's main resonance. There the body pulls
the string's polarisation normal to the top and hardly the parallel one, and
the shared delay tunes the lasting parallel one. F#4's first half second is
its normal member, and EJ65T's thicker E string is pulled further. So no
correction to the estimate would let EJ65T pass, and the tenor's nylon set
keeps EJ65C on that ground (README, Known gaps).

*Extended on 2026-10-29:* the nylon tenor took EJ65T in 0.4.21, once the test
read 1-2 s (above).

## 2026-10-28 — the 1-4.4 kHz band takes a ukulele's mode density at its own mean level, 0.4.13 (chosen by ear)

**What was decided.** The body bank is the flamenco guitar g21's, scaled to
ukulele size. Its strongest plate modes above T1 land at 1.7-2.2 kHz on the
soprano (1.27-1.6 kHz on the concert, 1.07-1.35 kHz on the tenor), where the
soprano's high notes' second and third partials meet a few strong, isolated
resonances. On the same notes its high register had 8-13 dB more energy at
1.2-2.5 kHz, relative to the fundamental, than the concert's, and a split
render traced that to the radiation bank, not the strings or the bridge. The
one counted ukulele top (Elie, Gautier, David and Curtit, Forum Acusticum
2011) has about 57 modes between 1 and 4.4 kHz and a flat mean mobility. The
physics gave three ways to bring the bank to that density, each defensible,
and no measurement of a ukulele body says which level the band should take.

**The letters** (A-D, on every Shape and Wood):

- A: the shipping engine, unchanged.
- B: each scaled mode in the band becomes a cluster at the measured density
  within a sixth of an octave of it, keeping its energy, microphone balance
  and residue sum.
- C: B, then each cluster's power is scaled so the band's smoothed level
  follows its own mean across 1-4.4 kHz. A plate's response is flat in the
  mean above its separate low modes, and a point-driven plate radiates a
  power independent of frequency below coincidence.
- D: B, then the band is brought to the level the measured guitar top
  radiates in the same band, lower than C on every Shape.

The set was a soprano phrase (Soprano D Tuning: let-ring notes on the A and E
strings at frets 5-12, then three downstrokes up the neck) and the same phrase
on Concert Strum, rendered through `AculeleProbe` at 48 kHz and matched to A
by whole-file RMS (trims: soprano -0.02 dB for B and C, +0.04 dB for D;
concert +0.33 dB for C, +0.54 dB for D).

**The owner listened and chose C.**

**What it licensed.** C ships in 0.4.13 on every Shape and Wood
(`buildBodyConfiguration`), with `Aculele.PlateBand` checking that at least 35
modes sound in the band (37-47 do; the bank alone had 18-25) and that its
level, smoothed over a sixth of an octave either side, rises less than 3 dB
over its mean (1.0-2.0 dB; the bank alone 4.1-5.2 dB). The band's level
moved typical playing, so `LevelMatchData.h` was re-pinned and four preset
trims moved by 0.4-0.5 dB. The development machine's demo renders take about
6% more CPU. Against the Duke arpeggio recording, the soprano's 1.6 and 2 kHz
third-octave bands come down 4 and 5 dB.

**What it did not license.** The density and the flat mean come from one
measured ukulele of unstated size, so this is not a ukulele body
measurement. The band's level is its own mean, chosen by ear over D's guitar
level; neither is a measured ukulele's.

**Two corrections to the set's key.** First, the set was rendered on 0.4.11
(`10d0428`), before 0.4.12's output stage merged, so its A was 0.4.11. The
shipped code, applied to that base, renders the two C files byte for byte; on
0.4.12 it differs from them only by 0.4.12's own change. Second, the key said C
keeps the band's total. Measured after the choice, C leaves the band's mean
power 0.5-1.1 dB lower at 48 kHz, because the lone peaks held more of it than
the gaps they now fill. What the owner heard is what ships; only that
description was wrong.

## 2026-10-27 — the guitar recording contour is off (measured, not by ear)

Acustra's capture voicing (`CaptureVoicingData.h`) corrects its close
microphones toward recorded steel-string flat-tops: -6 dB at 250 and 500 Hz
and +6 dB at 1.4 kHz. Against one real ukulele recording ("Ukulele Arpeggio",
Duke Sonic Dictionary, CC BY-NC 4.0, not distributed), with Aculele playing
the same notes on the same strings, the mean H2-H8 level difference in the
first 150 ms was about 16 dB with the contour and 7 dB (concert) and 11 dB
(soprano) without it. The contour is off (`guitarCaptureContour`), and
`ACULELE_GUITAR_CAPTURE_CONTOUR=1` restores it for comparison. The reference
is one recording of an unidentified instrument on a budget USB microphone,
so this is weak evidence; no listener has compared the two.

## 2026-10-27 — the name is Aculele (owner)

The owner suggested "aculele" and "ukurele" for the fork. Aculele was
recommended as fitting the portfolio's naming (repository
`virtual-instrument-aculele`, product `Aculele`, bundle and CLAP id
`cz.protocodus.aculele`), and the owner took it by creating the repository.

## 2026-10-27 — the bridge level comes from the one measured ukulele (measured; its reading chosen by ear)

Aculele inherited Acustra's `steelTopMobilityRatio`, 0.274, which brings the
flamenco guitar g21's bridge to a steel-string guitar's. That corrects
Acustra's proxy and says nothing about a ukulele. Elie, Gautier, David and
Curtit (Forum Acusticum 2011, Fig. 5) measured one ukulele at 0.009 s/kg
characteristic mobility, 1-6 kHz, with its usual rosewood bridge. With the
inherited ratio, Concert Mahogany's G string read 0.0051 s/kg
(`Tools/AculeleBridgeMobility.cpp`), and its C string 0.0025.

The level is the measurement's. Where it applies is not: the accelerometer
sat "at the base of the lowest string". On the paper's guitars that is the
bass-side edge, the G string's place. By pitch it is the C string. Each
reading is defensible and neither needs an invented number, so they went to
the owner as a lettered set (`bridge-listening-2026-10-27`). The set used
tab input of open C, open G, C5 on the A string, then a C downstroke,
through Concert Strum, level-matched on whole-file RMS:

- A: the shipping engine, ratio 0.274.
- B: the G reading, ratio 0.485 (G string 0.009 s/kg).
- C: the C reading, ratio 0.982 (C string 0.009 s/kg).

The owner liked B and C and chose C as a bit better, by ear. The ratio is
now 0.982, and `Aculele.BridgeMobility` holds Concert Mahogany's C string
at 0.009 s/kg within 3%. This licenses the C reading of one measurement,
not a fitted level: a bridge measured at both strings would settle it.

Against the one comparison recording (Duke Sonic Dictionary, CC BY-NC 4.0,
compared only), 1-1.6 kHz stays +5.6 to +10.1 dB too strong at every level
tried (0.274, 0.50 and 1.0). So that excess is not the bridge's, and no
bridge level was chosen to reduce it.

## 2026-10-28 — open strings lead a chord's shape only in first position, 0.4.11 (owner's choice, checked against a chord book)

The owner's direction for the fretting hand, "prefer empty strings, then
prefer lower frets", voiced one-channel chords up the neck as no chord book
does: G (B4 D5 G5) as 0-11-10-10, where the books fret 7-7-7-10, and D7
(D4 F#4 A4 C5) as 5220, where they fret 2223. Three options were offered:
keep the rule; open strings first only in first position, with no fretted
note above the 4th fret, and the lowest hand position above it; or another
rule. The owner chose the second, on the understanding that it would be
refined until no voicing got worse.

What it licensed: `firstPositionFret` = 4. Above it, of two shapes the one
with the lower highest fret wins, then the one with fewer open strings, and
a three-note stroke's free string is fretted, the open string tried last.
Where the hand already is still comes first, as in the original direction,
so D7 straight after a G at the 7th fret stays 5220.

The check is a measurement, for evaluation only: every voicing the
MIT-licensed chords-db (David Rubert, `@tombatossals/chords-db` 0.5.1,
`ukulele.json`, not distributed) lists with four distinct pitches for 13
chord types, and every close triad, strummed from a fresh hand on Concert
Strum. On Standard, voicings landing on a shape the book lists for that
chord rose from 276 to 391 of 401, and close triads from 120 to 180 of 288
(Low G 573 to 623 of 623 and 183 to 253 of 378; D tuning as Standard).
None that landed on a book shape moved off one. The rule alone, without the
fretted fill and the fewer-open tie-break, reached 385 and 146. E4 G4 B4
stays 0402, which the books fret 0432; both are in first position, where the
open strings still lead. No one has listened to the change.

## 2026-10-28 — the thumb's upstroke is its nail's, 0.4.8 (from a source, not by ear)

Under Thumb, a chord's upstroke takes the Pick's hard contact, as a Strum's
downstroke does (`thumbnailUpstrokes`, `AculeleEngine::nailStroke`). Going
up, the back of the thumb leads into the strings, and Bruce Watson's ukulele
notes strum up with "the nail of your thumb on the upstroke" ("Strumming",
brucewatsonmusic.com). The same notes find that the thumb alone, down and up,
"tends to make the upstroke louder than the downstroke"; the model does not
reproduce that, its upstroke being 1-7 dB brighter at 3-8 kHz at a level
within 0.5 dB. No thumbnail stroke has been measured; this reuses the Pick's
fit, as the nail downstroke does. A before/after preview went to the owner;
no listener has compared them.

## 2026-10-27 — the strumming hand for 0.3.0 (from sources, not by ear)

Five changes, each from a published description or measurement, and each a
`PerformanceRealism` switch except the new F0 key. With every switch off the
seven demos render bit-identically to 0.2.0. Per-fix before/after previews,
level-matched on whole-file RMS, went to the owner; no listener has yet
compared them, so none of this is a by-ear verdict.

- **Nail downstrokes** (`nailStrokes`). MasterClass's "How to Strum a
  Ukulele" teaches the downstroke on the index finger's nail and the
  upstroke on its pad. A nail is a hard edge the string slides off, so a
  downstroke takes the Pick's whole contact, which is GuitarSet's plectrum
  fit. No nail stroke has been measured; this reuses an existing fit and
  draws no new constant.
- **The hand's swing** (`strumPendulum`). The same lesson keeps the hand
  moving down on the beat and up between, through the strokes it skips. The
  restart after 4 beats or 2 s keeps the earlier rest rule's 2 s bound.
- **Chucks** (F0, held). A string the fretting hand lies on takes GuitarSet's
  measured muted stroke (0.589 level, 43-period T60), as the dead strings
  inside a strum already did; a chuck gives it to every string crossed.
- **Nylon fretting pitch** (`nylonFrettingPitch`). Varieschi and Gower's
  stretch law, Δf/f = ½(EA/T)ΔL/L, scales Acustra's steel finger spread by
  each string's own axial stiffness over tension and by the scale length.
- **Fingerstyle thumb** (`fingerstyleThumb`). In p-i-m-a fingerpicking the
  thumb plays the G string, so under Finger that string takes the Thumb's
  pad footprint.

## 2026-10-27 — preset levels leave headroom for hard playing (owner's direction, measured)

Playing 0.3.0 in Reason, the owner heard Tenor Picked Melody overdrive and
the other presets come out too loud with several notes at high velocity, and
asked for headroom without the presets sounding quiet. The presets had been
trimmed so each demo played at -18 LUFS. Measured before the -1 dBFS safety
limiter, four-note chords at velocity 127 in eighths peaked at +2.4 to
+4.9 dBFS, so every preset's hard playing was being limited.

The Output trims now bring the louder of two eighth-note phrases at velocity
127, the open triads and four-note chords up the neck, to -3 dBFS
(`Tests/HeadroomTests.cpp`). -3 dBFS is the highest whole-decibel level at
which the same chords as a sixteenth-note tremolo also stay under the limiter
(the closest, Tenor Picked Melody, peaks at -1.3 dBFS). A strum at velocity
100 now plays at -19 to -23 LUFS; three of Acustra's presets play the same
phrase at -16 to -18 LUFS. No listener has judged the new levels.

## 2026-10-27 — typical playing at -9 VU behind the shared output stage (owner's choice, measured)

The owner asked for typical playing (across the range, octaves and
velocities) to read about -7 dB on Reason's VU meter, for velocity-127
chords on Pick never to reach the red, and for every microphone and the
piezo to be calibrated alike. On Reason's channel meter as
`Tools/ReasonMeter.h` defines it, plucked chords read 7 to 9 dB above typical
playing and peak 11 to 15 dB above their own reading, so at -7 VU the hardest
chords either reach the red or clip; 0.3.1's peak rule held typical playing
near -13 VU. Offered -7 VU with more limiting, -9 VU with a clean peak
limiter, or the peak rule alone, the owner chose -9 VU with a clean peak
limiter.

What it licensed, each settled by measurement (`AculeleLevels --report`):

- `LevelMatchData.h` brings every shape, wood, Picking and Capture to -9 VU at
  0 dB Output; before, the cells spread over about 10 dB and Pick was 3 to
  4 dB hotter. The preset trims are 0.0 to -1.3 dB.
- Piezo Mix crossfades at equal power. Laid over the microphones at full
  level it added 1.5 to 5.7 dB; it now moves the level by -1.6 to +2.7 dB, the
  rest being how far the two sensors are correlated.
- The output ends in the portfolio's shared output stage
  (`Source/DSP/OutputStage.h`), after the owner asked for the same limiter in
  every new instrument. With its limiter alone the loudest chords read -3.5 to
  -0.1 VU; with the plucked instruments' guard (`kVuGuard`, acting only above
  -4 VU), every typical reading is unchanged to 0.01 dB and the loudest read
  -4.2 to -2.5 VU. Aculyre needs the guard to keep the lyre out of the red;
  Aculele adopts it so the stage is the same.

No listener has judged the new levels.
