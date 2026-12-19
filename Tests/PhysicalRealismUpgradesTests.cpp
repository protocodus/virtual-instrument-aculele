// Comprehensive physical-model verification for Aculele's 4 physical upgrades:
//   C: ukuleleNeckWoodyAttack (FretboardAdmittance + early 0.5-1 kHz woody attack)
//   D: ukuleleFleshSaddlePvdf (ContinuousPluckRelease Thumb + 22 deg + 1.5 g + PVDF ChargeAmp)
//   E: twoWayTensionBloom (Kirchhoff-Carrier tension bloom, in phase with the stretch)
//   F: studioMicNearField (Schoeps MK 4 / DPA 4006A + ProximityMotion + NearField)

#include "DSP/AculeleEngine.h"
#include "DSP/AculelePerformer.h"
#include "DSP/AculelePresets.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>
#include <vector>

namespace
{
constexpr double kRate = 48000.0;
constexpr double kPi = 3.14159265358979323846;
int gFailures = 0;

void expect(bool ok, const char* msg)
{
    if (!ok)
    {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++gFailures;
    }
}

aculele::PerformanceRealism realismFor(bool c, bool d, bool e, bool f) noexcept
{
    aculele::PerformanceRealism r {};
    r.ukuleleNeckWoodyAttack = c;
    r.ukuleleFleshSaddlePvdf = d;
    r.twoWayTensionBloom = e;
    r.studioMicNearField = f;
    return r;
}

std::vector<float> renderNotes(const aculele::EngineParameters& params,
                               const aculele::PerformanceRealism& realism,
                               const std::vector<std::pair<int, float>>& notes,
                               double seconds,
                               int blockSize = 64,
                               double rate = kRate,
                               std::vector<float>* piezoBusOut = nullptr)
{
    auto engine = std::make_unique<aculele::AculeleEngine>();
    engine->setPerformanceRealism(realism);
    engine->setParameters(params);
    engine->prepare(rate, blockSize);
    engine->setParameters(params);

    const int total = static_cast<int>(seconds * rate);
    std::vector<float> out(static_cast<std::size_t>(total * 2), 0.0f);
    std::vector<float> left(static_cast<std::size_t>(blockSize), 0.0f);
    std::vector<float> right(static_cast<std::size_t>(blockSize), 0.0f);
    std::vector<float> piezo(static_cast<std::size_t>(blockSize), 0.0f);
    if (piezoBusOut != nullptr)
        piezoBusOut->assign(static_cast<std::size_t>(total), 0.0f);

    for (const auto& [note, vel] : notes)
        engine->noteOn(note, vel);

    for (int pos = 0; pos < total; pos += blockSize)
    {
        const int n = std::min(blockSize, total - pos);
        aculele::AculeleEngine::OutputBuses buses {};
        buses.piezo = piezoBusOut != nullptr ? piezo.data() : nullptr;
        engine->process(left.data(), right.data(), buses, n);
        for (int i = 0; i < n; ++i)
        {
            const std::size_t s = static_cast<std::size_t>(pos + i);
            out[2 * s] = left[static_cast<std::size_t>(i)];
            out[2 * s + 1] = right[static_cast<std::size_t>(i)];
            if (piezoBusOut != nullptr)
                (*piezoBusOut)[s] = piezo[static_cast<std::size_t>(i)];
        }
    }
    return out;
}

double bandEnergyDft(const std::vector<float>& stereo, int startFrame, int numFrames,
                     double fLowHz, double fHighHz, double rate = kRate)
{
    const int n = std::min(numFrames, static_cast<int>(stereo.size() / 2) - startFrame);
    if (n <= 8)
        return 0.0;
    double energy = 0.0;
    const int kMin = std::max(1, static_cast<int>(std::floor(fLowHz * n / rate)));
    const int kMax = std::min(n / 2 - 1, static_cast<int>(std::ceil(fHighHz * n / rate)));
    for (int k = kMin; k <= kMax; ++k)
    {
        const double w = 2.0 * kPi * static_cast<double>(k) / static_cast<double>(n);
        const std::complex<double> step = std::polar(1.0, -w);
        std::complex<double> ph { 1.0, 0.0 }, sum { 0.0, 0.0 };
        for (int i = 0; i < n; ++i)
        {
            const std::size_t idx = static_cast<std::size_t>(startFrame + i);
            const double mono = 0.5 * (stereo[2 * idx] + stereo[2 * idx + 1]);
            const double win = 0.5 - 0.5 * std::cos(2.0 * kPi * static_cast<double>(i) / (n - 1));
            sum += win * mono * ph;
            ph *= step;
        }
        energy += std::norm(sum);
    }
    return energy;
}

double spectralCentroidHz(const std::vector<float>& stereo, int startFrame, int numFrames,
                          double maxHz = 8000.0, double rate = kRate)
{
    const int n = std::min(numFrames, static_cast<int>(stereo.size() / 2) - startFrame);
    if (n <= 8)
        return 0.0;
    double num = 0.0, den = 0.0;
    const int kMax = std::min(n / 2 - 1, static_cast<int>(std::ceil(maxHz * n / rate)));
    for (int k = 1; k <= kMax; ++k)
    {
        const double hz = static_cast<double>(k) * rate / static_cast<double>(n);
        const std::complex<double> step = std::polar(1.0, -2.0 * kPi * static_cast<double>(k) / n);
        std::complex<double> ph { 1.0, 0.0 }, sum { 0.0, 0.0 };
        for (int i = 0; i < n; ++i)
        {
            const std::size_t idx = static_cast<std::size_t>(startFrame + i);
            const double mono = 0.5 * (stereo[2 * idx] + stereo[2 * idx + 1]);
            const double win = 0.5 - 0.5 * std::cos(2.0 * kPi * static_cast<double>(i) / (n - 1));
            sum += win * mono * ph;
            ph *= step;
        }
        const double p = std::norm(sum);
        num += hz * p;
        den += p;
    }
    return den > 1.0e-30 ? (num / den) : 0.0;
}

double rmsDiff(const std::vector<float>& a, const std::vector<float>& b)
{
    const std::size_t n = std::min(a.size(), b.size());
    double s = 0.0;
    for (std::size_t i = 0; i < n; ++i)
    {
        const double d = static_cast<double>(a[i]) - static_cast<double>(b[i]);
        s += d * d;
    }
    return std::sqrt(s / std::max<std::size_t>(n, 1));
}

double rmsFrames(const std::vector<float>& stereo, int startFrame, int numFrames)
{
    const int n = std::min(numFrames, static_cast<int>(stereo.size() / 2) - startFrame);
    if (n <= 0)
        return 0.0;
    double s = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const std::size_t idx = static_cast<std::size_t>(startFrame + i);
        s += 0.5 * (static_cast<double>(stereo[2 * idx]) * stereo[2 * idx]
                    + static_cast<double>(stereo[2 * idx + 1]) * stereo[2 * idx + 1]);
    }
    return std::sqrt(s / n);
}

void testMechanismCIsolateAndWoodyAttack()
{
    aculele::EngineParameters params;
    params.shape = aculele::BodyShape::Concert;
    params.bodyMaterial = aculele::BodyMaterial::Mahogany;
    params.strings = aculele::StringMaterial::Nylon;
    params.picking = aculele::PickingTechnique::Finger;
    params.capture = aculele::CaptureType::StereoMic;
    params.room = 0.0f;
    params.detune = 0.0f;

    const std::vector<std::pair<int, float>> notes { { 60, 0.85f }, { 64, 0.85f }, { 67, 0.85f } };
    const auto a = renderNotes(params, realismFor(false, false, false, false), notes, 0.5);
    const auto c = renderNotes(params, realismFor(true, false, false, false), notes, 0.5);

    const double diff = rmsDiff(c, a);
    // First 25 ms (frames 0..1200) covers onset + 0.5-1 kHz woody contact unloading
    const double eLowA = bandEnergyDft(a, 0, 1200, 500.0, 1000.0);
    const double eLowC = bandEnergyDft(c, 0, 1200, 500.0, 1000.0);
    const double deltaDb = 10.0 * std::log10((eLowC + 1.0e-30) / (eLowA + 1.0e-30));
    // Whole-0.5s >2.5 kHz HF guard: C must add low-mid woody warmth, not >2.5 kHz noise
    const double eHiA = bandEnergyDft(a, 0, 16384, 2500.0, 16000.0);
    const double eHiC = bandEnergyDft(c, 0, 16384, 2500.0, 16000.0);
    const double hiDeltaDb = 10.0 * std::log10((eHiC + 1.0e-30) / (eHiA + 1.0e-30));
    float pkA = 0.0f, pkC = 0.0f;
    for (float x : a) pkA = std::max(pkA, std::abs(x));
    for (float x : c) pkC = std::max(pkC, std::abs(x));
    const double pkDiffDb = 20.0 * std::log10((pkC + 1.0e-12) / (pkA + 1.0e-12));
    std::printf("Mechanism C: rmsDiff=%.6g, first-25ms 500-1000 Hz delta=%+.2f dB, >2.5kHz=%+.2f dB, peakDelta=%+.2f dB\n",
                diff, deltaDb, hiDeltaDb, pkDiffDb);
    expect(diff > 1.0e-4, "Mechanism C should produce audible delta over baseline A");
    expect(deltaDb > 0.25 && deltaDb < 12.0, "Mechanism C should lift 0.5-1 kHz early woody attack physically");
    expect(hiDeltaDb <= 1.2, "Mechanism C must not inject >2.5 kHz broadband noise hiss");
    expect(pkDiffDb <= 2.0, "Mechanism C must not introduce severe strum peak spikes");
}

void testMechanismDThumbVsFingerAndPiezo()
{
    aculele::EngineParameters thumbP;
    thumbP.shape = aculele::BodyShape::Tenor;
    thumbP.strings = aculele::StringMaterial::Nylon;
    thumbP.picking = aculele::PickingTechnique::Thumb;
    thumbP.capture = aculele::CaptureType::StereoMic;
    thumbP.room = 0.0f;

    aculele::EngineParameters fingerP = thumbP;
    fingerP.picking = aculele::PickingTechnique::Finger;

    const auto rD = realismFor(false, true, false, false);
    // Test E4 (MIDI 64) spectral centroid AND >1.5 kHz / <1.5 kHz treble balance
    // separating continuous rolling flesh Thumb from nail Finger.
    const auto thumbOut = renderNotes(thumbP, rD, { { 64, 0.70f } }, 0.35);
    const auto fingerOut = renderNotes(fingerP, rD, { { 64, 0.70f } }, 0.35);
    const double cThumb = spectralCentroidHz(thumbOut, 0, 4096);
    const double cFinger = spectralCentroidHz(fingerOut, 0, 4096);
    const double thumbHiDb = 10.0 * std::log10(
        (bandEnergyDft(thumbOut, 240, 2400, 1500.0, 8000.0) + 1.0e-30)
        / (bandEnergyDft(thumbOut, 240, 2400, 100.0, 1500.0) + 1.0e-30));
    const double fingerHiDb = 10.0 * std::log10(
        (bandEnergyDft(fingerOut, 240, 2400, 1500.0, 8000.0) + 1.0e-30)
        / (bandEnergyDft(fingerOut, 240, 2400, 100.0, 1500.0) + 1.0e-30));
    std::printf("Mechanism D: Thumb E4 centroid=%.1f Hz (>1.5k=%.1f dB) vs Finger=%.1f Hz (>1.5k=%.1f dB)\n",
                cThumb, thumbHiDb, cFinger, fingerHiDb);
    expect(cFinger > cThumb + 35.0 && fingerHiDb > thumbHiDb + 4.0,
           "Flesh Thumb should sound materially warmer than Nail Finger");

    // Check Capture::Piezo difference between A and D (PVDF + 1.5g + 22 deg)
    aculele::EngineParameters piezoP = thumbP;
    piezoP.capture = aculele::CaptureType::Piezo;
    const auto pA = renderNotes(piezoP, realismFor(false, false, false, false), { { 64, 0.85f } }, 0.25);
    const auto pD = renderNotes(piezoP, rD, { { 64, 0.85f } }, 0.25);
    const double pDiff = rmsDiff(pA, pD);
    std::printf("Mechanism D Piezo path delta vs baseline A: %.6g\n", pDiff);
    expect(pDiff > 1.0e-4, "Mechanism D should audibly update the Piezo path");
}

void testMechanismEBloomScalingAndPassivity()
{
    aculele::EngineParameters fluoro;
    fluoro.shape = aculele::BodyShape::Tenor;
    fluoro.strings = aculele::StringMaterial::Fluorocarbon;
    fluoro.picking = aculele::PickingTechnique::Strum;
    fluoro.room = 0.0f;
    fluoro.detune = 0.0f;

    const auto rA = realismFor(false, false, false, false);
    const auto rE = realismFor(false, false, true, false);
    const auto ffA = renderNotes(fluoro, rA, { { 67, 1.0f }, { 60, 1.0f }, { 64, 1.0f }, { 69, 1.0f } }, 0.6);
    const auto ppA = renderNotes(fluoro, rA, { { 67, 0.20f }, { 60, 0.20f }, { 64, 0.20f }, { 69, 0.20f } }, 0.6);
    const auto ffE = renderNotes(fluoro, rE, { { 67, 1.0f }, { 60, 1.0f }, { 64, 1.0f }, { 69, 1.0f } }, 0.6);
    const auto ppE = renderNotes(fluoro, rE, { { 67, 0.20f }, { 60, 0.20f }, { 64, 0.20f }, { 69, 0.20f } }, 0.6);

    const double diffFf = rmsDiff(ffE, ffA);
    const double diffPp = rmsDiff(ppE, ppA);
    const double hiFfA = bandEnergyDft(ffA, 1000, 16384, 1500.0, 6000.0);
    const double loFfA = bandEnergyDft(ffA, 1000, 16384, 150.0, 1500.0);
    const double hiPpA = bandEnergyDft(ppA, 1000, 16384, 1500.0, 6000.0);
    const double loPpA = bandEnergyDft(ppA, 1000, 16384, 150.0, 1500.0);
    const double hiFfE = bandEnergyDft(ffE, 1000, 16384, 1500.0, 6000.0);
    const double loFfE = bandEnergyDft(ffE, 1000, 16384, 150.0, 1500.0);
    const double hiPpE = bandEnergyDft(ppE, 1000, 16384, 1500.0, 6000.0);
    const double loPpE = bandEnergyDft(ppE, 1000, 16384, 150.0, 1500.0);
    const double bloomDeltaA = 10.0 * std::log10((hiFfA / std::max(loFfA, 1.0e-30))
                                                / (hiPpA / std::max(loPpA, 1.0e-30)));
    const double bloomDeltaDb = 10.0 * std::log10((hiFfE / std::max(loFfE, 1.0e-30))
                                                / (hiPpE / std::max(loPpE, 1.0e-30)));
    const double relativeFf = diffFf / std::max(rmsFrames(ffA, 0, static_cast<int>(ffA.size() / 2)), 1.0e-30);
    const double relativePp = diffPp / std::max(rmsFrames(ppA, 0, static_cast<int>(ppA.size() / 2)), 1.0e-30);
    std::printf("Mechanism E: ff rmsDiff=%.6g (pp rmsDiff=%.6g), relative to the note ff=%.4g pp=%.4g, "
                "ff-pp (>1.5k/<1.5k) ratio E=%+.2f dB vs A=%+.2f dB (excess=%+.2f dB)\n",
                diffFf, diffPp, relativeFf, relativePp, bloomDeltaDb, bloomDeltaA, bloomDeltaDb - bloomDeltaA);
    expect(diffFf > 1.0e-4, "Mechanism E should measurably shape hard Fluorocarbon strums");
    // The bloom is the string's Kirchhoff-Carrier tension, which goes as the
    // square of its motion: relative to the note, a strum at velocity 1.0
    // must change far more than one at 0.2. 1.0.0 asserted instead that the
    // hard strum came out at least 0.8 dB brighter above 1.5 kHz than with
    // the bloom off; that brightness was the energy its late resonator
    // pumped into the string (Aculele.TensionBloomPassivity), and the
    // in-phase bloom's sidebands need not raise that band.
    expect(relativeFf > 10.0 * relativePp,
           "Mechanism E should grow with the square of the string's motion");

    // 6-second continuous passivity check on held Fluorocarbon ff chord
    const auto longChord = renderNotes(fluoro, rE,
        { { 67, 1.0f }, { 60, 1.0f }, { 64, 1.0f }, { 69, 1.0f } }, 6.0);
    const double earlyRms = rmsFrames(longChord, 0, static_cast<int>(0.5 * kRate));
    const double midRms = rmsFrames(longChord, static_cast<int>(2.0 * kRate), static_cast<int>(1.0 * kRate));
    const double tailRms = rmsFrames(longChord, static_cast<int>(5.0 * kRate), static_cast<int>(1.0 * kRate));
    std::printf("Mechanism E 6 s chord passivity: early=%.5f mid=%.5f tail=%.5f\n",
                earlyRms, midRms, tailRms);
    expect(earlyRms > midRms && midRms > tailRms && tailRms < 0.05 * earlyRms,
           "Mechanism E 6 s held ff chord must decay strictly passively without limit cycles");
}

void testMechanismFMicCapsulesAndPiezoIsolation()
{
    const auto rA = realismFor(false, false, false, false);
    const auto rF = realismFor(false, false, false, true);

    aculele::EngineParameters stereoP;
    stereoP.capture = aculele::CaptureType::StereoMic;
    stereoP.piezoMix = 0.0f;
    stereoP.room = 0.1f;

    std::vector<float> busA, busF;
    const auto sA = renderNotes(stereoP, rA, { { 60, 0.8f }, { 64, 0.8f } }, 0.4, 64, kRate, &busA);
    const auto sF = renderNotes(stereoP, rF, { { 60, 0.8f }, { 64, 0.8f } }, 0.4, 64, kRate, &busF);
    const double stereoDiff = rmsDiff(sA, sF);
    const double busDiff = rmsDiff(busA, busF);
    std::printf("Mechanism F: StereoMic delta=%.6g, separate Piezo bus delta=%.6g\n", stereoDiff, busDiff);
    expect(stereoDiff > 1.0e-3, "Mechanism F should shape StereoMic capture");
    expect(busDiff == 0.0, "Mechanism F must leave the separate Piezo bus bit-identical");

    aculele::EngineParameters monoP = stereoP;
    monoP.capture = aculele::CaptureType::MonoMic;
    const auto mA = renderNotes(monoP, rA, { { 60, 0.8f }, { 64, 0.8f } }, 0.4);
    const auto mF = renderNotes(monoP, rF, { { 60, 0.8f }, { 64, 0.8f } }, 0.4);
    expect(rmsDiff(mA, mF) > 1.0e-3, "Mechanism F should shape MonoMic capture");

    aculele::EngineParameters piezoP = stereoP;
    piezoP.capture = aculele::CaptureType::Piezo;
    piezoP.room = 0.0f;
    const auto pA = renderNotes(piezoP, rA, { { 60, 0.8f }, { 64, 0.8f } }, 0.4);
    const auto pF = renderNotes(piezoP, rF, { { 60, 0.8f }, { 64, 0.8f } }, 0.4);
    expect(rmsDiff(pA, pF) == 0.0, "Mechanism F must leave CaptureType::Piezo bit-identical");
}

// The microphones observe the body and room; they do not keep the instrument
// awake. A chord let go reaches the idle flush, and a host can suspend, on the
// same block with F on as with F off (before 1.0.1, 3.0-5.2 s later on the
// factory demos, held up by a capsule tail ~200 dB under the chord), and from
// there F on puts out exact zeros.
void testMechanismFSleepsWithTheInstrument()
{
    constexpr int block = 256;
    const auto firstSuspend = [] (bool f, bool& silentAfter)
    {
        auto engine = std::make_unique<aculele::AculeleEngine>();
        const auto params = aculele::engineParameters(aculele::factoryPresets[0]);
        engine->setPerformanceRealism(realismFor(false, true, false, f));
        engine->setParameters(params);
        engine->prepare(kRate, block);
        engine->setParameters(params);
        for (const int note : { 67, 60, 64, 69 })
            engine->noteOn(note, 0.8f);
        std::vector<float> l(block), r(block);
        const long letGo = static_cast<long>(0.5 * kRate);
        const long limit = static_cast<long>(40.0 * kRate);
        long suspendedAt = -1;
        silentAfter = true;
        for (long pos = 0; pos < limit; pos += block)
        {
            if (pos == letGo / block * block)
                engine->allNotesOff();
            engine->process(l.data(), r.data(), block);
            bool silent = true;
            for (int i = 0; i < block; ++i)
                silent = silent && l[static_cast<std::size_t>(i)] == 0.0f
                                && r[static_cast<std::size_t>(i)] == 0.0f;
            if (suspendedAt >= 0)
                silentAfter = silentAfter && silent;
            else if (silent && engine->suspend())
                suspendedAt = pos + block;
        }
        return suspendedAt;
    };
    bool silentOff = false, silentOn = false;
    const long off = firstSuspend(false, silentOff);
    const long on = firstSuspend(true, silentOn);
    std::printf("Mechanism F idle: suspended at %.3f s with F off, %.3f s with F on\n",
                static_cast<double>(off) / kRate, static_cast<double>(on) / kRate);
    expect(off > 0 && on == off,
           "Mechanism F must let the instrument reach idle on the block it would without it");
    expect(silentOff && silentOn, "A suspended instrument must stay exactly silent");
}

void testAdversarialAndMultiRateContracts()
{
    for (double rate : { 8000.0, 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        for (int blk : { 1, 64, 2048 })
        {
            aculele::AculeleEngine engine;
            aculele::EngineParameters p;
            p.room = 0.25f;
            p.piezoMix = 0.35f;
            engine.setParameters(p);
            engine.prepare(rate, blk);
            engine.noteOn(std::numeric_limits<int>::max(), std::numeric_limits<float>::quiet_NaN());
            engine.noteOn(64, std::numeric_limits<float>::infinity());
            engine.noteOn(69, 64.0f);
            engine.setPitchBend(std::numeric_limits<float>::quiet_NaN(), 1);
            engine.setMasterTuneCents(1.0e9f);
            engine.setPalmMutePressure(-10.0f);
            std::vector<float> l(static_cast<std::size_t>(blk), 0.0f);
            std::vector<float> r(static_cast<std::size_t>(blk), 0.0f);
            std::vector<float> pz(static_cast<std::size_t>(blk), 0.0f);
            engine.process(l.data(), r.data(), { pz.data() }, blk);
            bool finite = true;
            for (int i = 0; i < blk; ++i)
            {
                const auto u = static_cast<std::size_t>(i);
                finite = finite && std::isfinite(l[u]) && std::isfinite(r[u]) && std::isfinite(pz[u])
                      && std::abs(l[u]) <= 1.0f && std::abs(r[u]) <= 1.0f;
            }
            expect(finite, "adversarial note/control input must remain finite and bounded");
        }
    }
    std::puts("Adversarial and multi-rate stability contracts passed");
}

// The owner chose candidate B, D + E + F, by ear. E is off since 1.0.1: no
// formulation of it tried is passive (PerformanceRealism.h,
// Docs/decisions.md 2026-12-19), so the default is D + F.
void testDefaultCandidateIsDEF()
{
    const aculele::PerformanceRealism def {};
    expect(!def.ukuleleNeckWoodyAttack
           && def.ukuleleFleshSaddlePvdf
           && !def.twoWayTensionBloom
           && def.studioMicNearField,
           "Default candidate PerformanceRealism must be D + F (C and E disabled)");

    aculele::EngineParameters params;
    params.shape = aculele::BodyShape::Concert;
    params.bodyMaterial = aculele::BodyMaterial::Mahogany;
    params.strings = aculele::StringMaterial::Nylon;
    params.picking = aculele::PickingTechnique::Strum;
    params.capture = aculele::CaptureType::StereoMic;
    params.piezoMix = 0.25f;
    params.room = 0.10f;
    params.detune = 0.0f;

    std::vector<float> busDefault, busDEF;
    const std::vector<std::pair<int, float>> notes { { 60, 0.85f }, { 64, 0.85f }, { 67, 0.85f } };
    const auto outDefault = renderNotes(params, def, notes, 0.25, 64, kRate, &busDefault);
    const auto outDEF = renderNotes(params, realismFor(false, true, false, true), notes, 0.25, 64, kRate, &busDEF);
    expect(rmsDiff(outDefault, outDEF) == 0.0 && rmsDiff(busDefault, busDEF) == 0.0,
           "Default candidate engine must be bit-identical to D + F");
    std::puts("Default candidate D + F identity contract passed");
}
} // namespace

int main()
{
    testMechanismCIsolateAndWoodyAttack();
    testMechanismDThumbVsFingerAndPiezo();
    testMechanismEBloomScalingAndPassivity();
    testMechanismFMicCapsulesAndPiezoIsolation();
    testMechanismFSleepsWithTheInstrument();
    testAdversarialAndMultiRateContracts();
    testDefaultCandidateIsDEF();
    if (gFailures == 0)
        std::puts("All PhysicalRealismUpgrades tests passed");
    return gFailures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
