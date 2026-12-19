#pragma once

namespace aculele
{

// Offline comparison switches, not performance controls or saved plug-in
// parameters. Production uses the defaults. Configure before prepare(), or
// while stopped: changing these options clears the instrument's sound state.
// Keeping the mechanisms independent makes their audible/CPU contribution
// testable without maintaining separate engine implementations.
struct PerformanceRealism
{
    bool contactRelease { true };
    bool coherentHand { true };
    bool gestureDamping { true };
    // The quieter contacts expose intrinsic-filter retuning discontinuities.
    // Keep their continuity repair independently ablatable as well.
    bool retuneContinuity { true };
    // An upstroke strikes the treble strings harder and the bass strings
    // lighter than a downstroke (AculeleEngine::initialisePluck).
    bool strokeDepth { true };
    // Single picked notes alternate down and up as a plectrum does
    // (Performer::flushNoteGroup).
    bool alternatePicking { true };
    // A released fretted note falls toward the previous fret as the lifting
    // fingertip becomes the string's end (AculeleEngine::beginReleaseFall).
    bool releasePitchFall { true };
    // Under Finger the thumb and fingers pluck a chord of three or four
    // strings together instead of sweeping it
    // (AculeleEngine::fingerChordOffsetSamples).
    bool fingerChords { true };
    // A strum crossing a string inside its span that the chord leaves out
    // gives it a dead stroke under the fretting hand that mutes it
    // (AculeleEngine::muteStroke).
    bool mutedStrings { true };
    // Each string of a swept stroke sounds at its own moment about the
    // sweep, as a pick meets real strings (AculeleEngine::strumScatterSamples).
    bool strumScatter { true };
    // Under Pick two notes on one sample are a stroke across their two
    // strings, swept as a strum is (Performer::flushNoteGroup).
    bool twoStringStrokes { true };
    // A stroke's span grows less than in proportion to the strings it
    // crosses, so a small stroke crosses each string more slowly
    // (AculeleEngine::strumDelaySamples).
    bool strokeSpanLaw { true };
    // A stroke strikes the strings it enters and leaves on more lightly than
    // those between them, and an upstroke tilts its strings by the stroke's
    // own measure (AculeleEngine::strumEdgeGain, initialisePluck).
    bool strokeEdges { true };
    // Restrain the independent pick-contact roughness while retaining the
    // calibrated displacement/velocity release (AculeleEngine::initialisePluck).
    // An authored sound refinement; this is not a measured pick-noise level.
    bool restrainedPickRoughness { true };
    // Keep the room's low end near the stereo centre without changing its
    // mono return, timing or dry microphones. An authored mix refinement.
    bool roomBassCoherence { true };
    // A fretting finger supplies work even when the held string is quiet.
    // The finite work/velocity map is authored, not a measured hand force.
    bool hammerWork { true };
    // A descending connected gesture releases a lateral pluck at the old
    // fret, with its own finite work rather than a downward hammer impact.
    bool pullOffPluck { true };
    // An authored bounded separation for two simultaneous Finger notes,
    // informed by the existing GuitarSet pair analysis (intent is ambiguous).
    bool fingerPairs { true };
    // Receiver-specific early-reflection distances and microphone patterns.
    bool directionalRoom { true };
    // Correct the high-rate room conversion's unintended spectral loss.
    bool roomRateConversion { true };
    // Keep crossed-but-unused strings under the fretting hand while the
    // associated chord is held, rather than releasing them on a fixed timer.
    bool heldShapeMute { true };
    // Each contact's pitch differs a little, a fretted one's by the fretting
    // finger's own press, within GuitarSet's bounds
    // (AculeleEngine::frettingPitchCents).
    bool frettingPitch { true };
    // Append setup switches so existing positional aggregate initialization
    // preserves the meaning of the older fields.
    // Continuous fixed torso/back and forearm/top contact loss on the body,
    // including while strings are held and after release. A bounded authored
    // posture, not string palm muting or a MIDI note-off envelope.
    bool playerBodyLoading { true };
    // A one-channel strum of three notes frets a chord tone on the string
    // they leave free, as a ukulele chord sounds all four
    // (AculeleEngine::chordFillNote, fillStroke).
    bool chordFill { true };
    // A fretted nylon string's pitch spread is the finger's steel spread
    // scaled by the string's axial stiffness over its tension and by the
    // scale length (AculeleEngine::frettingPitchHalfWidth).
    bool nylonFrettingPitch { true };
    // Under Strum a downstroke meets the strings with the index finger's
    // nail, the Pick's hard contact, and an upstroke with its pad
    // (AculeleEngine::nailStroke).
    bool nailStrokes { true };
    // Under Thumb a downstroke meets the strings with the thumb's pad and an
    // upstroke with its nail, the Pick's hard contact
    // (AculeleEngine::nailStroke).
    bool thumbnailUpstrokes { true };
    // Under Finger the thumb plucks the G string and the fingers the other
    // three; on their flesh (fingerNails off) the thumb's pad is the broader
    // (AculeleEngine::initialisePluck).
    bool fingerstyleThumb { true };
    // Under Finger the thumb and fingers pluck with their nails, the Pick's
    // hard contact (AculeleEngine::nailStroke).
    bool fingerNails { true };
    // Automatic strokes follow the strumming hand's down-up swing, which
    // keeps time through the strokes it skips, instead of alternating stroke
    // by stroke and restarting after a dotted eighth
    // (Performer::pendulumUpstroke).
    bool strumPendulum { true };
    // The string's own lengthwise force: the stretch its vibration adds,
    // reaching the saddle down-force through the break angle
    // (AculeleEngine::renderStringAxialForce).
    bool stringAxialForce { true };
    // Carry that force along the string as longitudinal waves, with their
    // resonances. Off, the stretch acts at once along the whole string, a
    // uniform tension with no longitudinal resonance.
    bool axialWaves { true };
    // Scale the contact release arc by the local transverse compliance
    // (p(1 - p) / (p0(1 - p0)))^0.22 so stiffer bridgeward contacts unload
    // faster and more compliant soundhole-ward contacts unload more warmly.
    bool pluckBoundaryCompliance { true };
    // Keep the solved release hump non-negative (|X|, chosen in 0.4.39 at
    // Docs/decisions.md; AculeleEngine::writePickRelease). Off, the direction
    // follows the sign of the sampled cross term X (pre-0.4.39), which flips
    // with velocity on some notes.
    bool pickReleaseDirection { true };
    // In a line played legato, a key overlapping the last note takes that
    // note's string when no free string is under the hand
    // (AculeleEngine::chooseString). Off, a note never takes a string whose
    // key is down while another serves.
    bool legatoLines { true };
    // A chord still forming (keys inside the chord window) refrets a note
    // that has already sounded when the next key needs its string or the
    // shape leaves one hand; the note is plucked again where the whole shape
    // puts it (AculeleEngine::reshapeFormingChord). Off, a sounded note keeps
    // its string and only attacks not yet struck move.
    bool formingChordMovesSounded { true };
    // A chord (two or more keys on one sample, or still forming) that cannot
    // be held in one hand beside an older chord's keys still down is fretted
    // as if those had been let go: it takes their strings where the hand
    // is, and the notes on the strings it takes end (AculeleEngine::planChord,
    // reshapeFormingChord, takeHandForChord). A key held on its own keeps
    // its string. Off, every key that is down keeps its string, and a chord
    // change played with the keys overlapping is fretted around the old
    // chord, up the neck.
    bool chordChangeTakesHand { true };
    // Mechanism C: featherweight mahogany/koa ukulele neck bending admittance
    // (FretboardAdmittance) coupled to the strings and heel joint, plus early
    // 0.5-1 kHz finger/nail contact unloading impulse into the low-mid
    // neck/body modes. Disabled by default so the candidate combines D + E + F
    // (available for isolated ablation tests).
    bool ukuleleNeckWoodyAttack { false };
    // Mechanism D: continuous-time flesh Thumb release (ContinuousPluckRelease
    // + wider flesh GaussianAperture), physical ~22-degree ukulele tie-bar
    // break angle, ~1.5 g ukulele bone saddle mass, and bonded PVDF film +
    // OPA1642 charge amplifier on the Piezo sensor path.
    bool ukuleleFleshSaddlePvdf { true };
    // Mechanism E: the tension bloom. The string's Kirchhoff-Carrier tension,
    // its stretch at each instant with the mean removed, shortens and
    // lengthens its loop in phase with that stretch, so a hard stroke's
    // partials gather sidebands (AculeleEngine::applyTensionBloom).
    // Off by default, because it is not passive. Switched on, a decoupled G4
    // on the Concert's or the Soprano's fluorocarbon string, Pick, velocity
    // 127, gains 0.4-3.6 dB within a 25 ms window at 44.1-96 kHz, and the
    // Soprano Thumb preset's loudest chords on Pick grow until the loop's
    // bound and read +3.1 VU (Docs/decisions.md, 2026-12-19). The likely
    // cause: the modulation acts at the loop's one read, so the energy that
    // partial pairs exchange through the stretch has no reciprocal term to
    // balance it, as it has in the continuous string. 1.0.0's form, a
    // resonator answering a quarter-cycle late, was not passive either.
    bool twoWayTensionBloom { false };
    // Mechanism F: studio condenser microphone capsules (Schoeps CMC 6 MK 4
    // stereo pair, DPA 4006A mono omni), relative cardioid proximity shelf
    // (ProximityMotion), and close-range rigid-sphere near-field diffraction
    // cues (NearField) on the microphone capture paths.
    bool studioMicNearField { true };
};

} // namespace aculele
