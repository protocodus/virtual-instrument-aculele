// Unit and engine integration tests for PickBendingProfile and double-precision StringLoop paths.
#include "DSP/AculeleEngine.h"
#include "ProtocodusDSP/Pickups/PickBendingProfile.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <vector>

namespace aculele
{
struct AculeleEngineTestAccess
{
    static int loopLength(const AculeleEngine& engine, int string)
    {
        const auto& voice = engine.voices_[static_cast<std::size_t>(string)];
        return std::clamp(
            static_cast<int>(std::round(voice.loops[0].targetDelay)), 8,
            engine.activeDelaySamples() - 3);
    }

    static double frameScale(const AculeleEngine& engine, int string)
    {
        const auto& voice = engine.voices_[static_cast<std::size_t>(string)];
        const int length = loopLength(engine, string);
        return voice.contactPeriodSamples > 0.0f
            ? static_cast<double>(voice.contactPeriodSamples) / static_cast<double>(length)
            : 1.0;
    }

    static double inharmonicity(const AculeleEngine& engine, int string)
    {
        return static_cast<double>(engine.voices_[static_cast<std::size_t>(string)].dispersionDesignInharmonicity);
    }

    static std::vector<double> readLoopLine(const AculeleEngine& engine, int string)
    {
        const auto& loop = engine.voices_[static_cast<std::size_t>(string)].loops[0];
        const int length = loopLength(engine, string);
        const unsigned mask = static_cast<unsigned>(loop.delay.size()) - 1u;
        std::vector<double> out(static_cast<std::size_t>(length));
        for (int sample = 1; sample <= length; ++sample)
        {
            const unsigned idx = static_cast<unsigned>(loop.writeIndex - sample) & mask;
            out[static_cast<std::size_t>(sample - 1)] = static_cast<double>(loop.delay[idx]);
        }
        return out;
    }

    // Re-run initialisePluck on an engine after noteOn(midiNote, velocity, channel)
    // with saved pre-noteOn RNG state and dispersionDesignInharmonicity zeroed,
    // so only the engine's own bendingWidth calculation differs.
    static std::vector<double> noteOnLineWithoutBending(
        aculele::PickingTechnique picking, int midiNote, float velocity,
        int channel, int string, int harmonic)
    {
        auto engine = std::make_unique<AculeleEngine>();
        EngineParameters parameters;
        parameters.shape = BodyShape::Tenor;
        parameters.strings = StringMaterial::Fluorocarbon;
        parameters.picking = picking;
        engine->setParameters(parameters);
        engine->prepare(48000.0, 256);
        engine->setStringPerChannelMode(true);

        auto& voice = engine->voices_[static_cast<std::size_t>(string)];
        const auto savedVoice = voice;
        const auto savedHand = engine->hand_;
        const auto savedNoteOrder = engine->noteOrder_;

        if (harmonic > 1)
            engine->startNote(string, harmonic, midiNote, velocity, channel, 0, false);
        else
            engine->noteOn(midiNote, velocity, channel);

        const int resolvedMidi = voice.midiNote;
        const int resolvedFret = voice.fret;
        const int resolvedHarmonic = voice.harmonic;
        const float resolvedDetune = voice.noteDetuneCents;
        const float resolvedVelocity = voice.velocity;
        const float resolvedParallelSign = voice.pluckParallelSign;
        const auto resolvedGesture = voice.pluckGesture;
        const float resolvedEdgeGain = voice.strokeEdgeGain;
        const bool resolvedStrumming = voice.strumming;
        const float resolvedSpeakingLength = voice.speakingLengthMetres;
        const float resolvedSpeakingFret = voice.speakingFret;

        voice = savedVoice;
        engine->hand_ = savedHand;
        engine->noteOrder_ = savedNoteOrder;
        voice.played = true;
        voice.midiNote = resolvedMidi;
        voice.fret = resolvedFret;
        voice.harmonic = resolvedHarmonic;
        voice.noteDetuneCents = resolvedDetune;
        voice.velocity = resolvedVelocity;
        voice.pluckParallelSign = resolvedParallelSign;
        voice.pluckGesture = resolvedGesture;
        voice.strokeEdgeGain = resolvedEdgeGain;
        voice.strumming = resolvedStrumming;
        voice.speakingLengthMetres = resolvedSpeakingLength;
        voice.speakingFret = resolvedSpeakingFret;

        engine->configureVoice(voice, string, resolvedMidi, true, true);
        voice.dispersionDesignInharmonicity = 0.0f;
        engine->initialisePluck(voice, string, velocity, false);
        return readLoopLine(*engine, string);
    }

    static std::vector<double> renderWritePickReleaseZeroShare(
        AculeleEngine& engine, int string, bool withBending)
    {
        auto& voice = engine.voices_[static_cast<std::size_t>(string)];
        auto loop = voice.loops[0];
        loop.reset();
        loop.setCurrentDelay(loop.targetDelay);
        const int length = loopLength(engine, string);
        const float period = voice.contactPeriodSamples;
        const double scale = frameScale(engine, string);
        const double bendingWidth = withBending && voice.dispersionDesignInharmonicity > 0.0f
            ? std::sqrt(static_cast<double>(voice.dispersionDesignInharmonicity))
                * scale / (2.0 * 3.14159265358979323846)
            : 0.0;
        engine.writePickRelease(loop, length, 0.05f, 0.2f * static_cast<float>(scale),
                                0.01f, 1, 0.0f, 0.0, loop.targetDelay, period,
                                bendingWidth);
        const unsigned mask = static_cast<unsigned>(loop.delay.size()) - 1u;
        std::vector<double> out(static_cast<std::size_t>(length));
        for (int sample = 1; sample <= length; ++sample)
        {
            const unsigned idx = static_cast<unsigned>(loop.writeIndex - sample) & mask;
            out[static_cast<std::size_t>(sample - 1)] = static_cast<double>(loop.delay[idx]);
        }
        return out;
    }

    static std::vector<double> renderApplyPickBendingCompliance(
        AculeleEngine& engine, int string, bool withBending, double slipPole)
    {
        auto& voice = engine.voices_[static_cast<std::size_t>(string)];
        auto loop = voice.loops[0];
        loop.reset();
        loop.setCurrentDelay(loop.targetDelay);
        const int length = loopLength(engine, string);
        const float period = voice.contactPeriodSamples;
        const double scale = frameScale(engine, string);
        const float position = 0.2f * static_cast<float>(scale);
        const float height = 0.05f;
        const auto triangleAt = [position] (double phase)
        {
            return phase < position
                ? phase / position
                : (1.0 - phase) / (1.0 - position);
        };
        const float endpoint = static_cast<float>(triangleAt(0.0));
        for (int sample = 0; sample < length; ++sample)
        {
            const float phase = static_cast<float>(sample) / static_cast<float>(length);
            const float value = static_cast<float>(triangleAt(phase)) - endpoint;
            loop.delay[static_cast<std::size_t>(AculeleEngine::maximumDelaySamples - sample - 1)]
                = height * value;
        }
        engine.releaseOverPeriod(loop, length, period, slipPole);
        if (withBending && voice.dispersionDesignInharmonicity > 0.0f)
        {
            const double bendingWidth
                = std::sqrt(static_cast<double>(voice.dispersionDesignInharmonicity))
                * scale / (2.0 * 3.14159265358979323846);
            engine.applyPickBendingCompliance(loop, length, height, position, 0.01f,
                                              bendingWidth, slipPole, period);
        }
        const unsigned mask = static_cast<unsigned>(loop.delay.size()) - 1u;
        std::vector<double> out(static_cast<std::size_t>(length));
        for (int sample = 1; sample <= length; ++sample)
        {
            const unsigned idx = static_cast<unsigned>(loop.writeIndex - sample) & mask;
            out[static_cast<std::size_t>(sample - 1)] = static_cast<double>(loop.delay[idx]);
        }
        return out;
    }

    static void startHarmonicNote(AculeleEngine& engine, int string, int harmonic,
                                  int midiNote, float velocity, int channel)
    {
        engine.startNote(string, harmonic, midiNote, velocity, channel, 0, false);
    }

    static double advancePairParityError(double sampleRate)
    {
        auto engine = std::make_unique<AculeleEngine>();
        EngineParameters parameters;
        parameters.shape = BodyShape::Tenor;
        parameters.strings = StringMaterial::Fluorocarbon;
        parameters.picking = PickingTechnique::Pick;
        engine->setParameters(parameters);
        engine->prepare(sampleRate, 256);
        engine->setStringPerChannelMode(true);
        engine->noteOn(84, 0.9f, 4);

        auto& voice = engine->voices_[3];
        auto singleNormal = voice.loops[0];
        auto singleParallel = voice.loops[1];
        auto pairedNormal = voice.loops[0];
        auto pairedParallel = voice.loops[1];

        // Clear broadLossMix if set so advancePair's fast path executes.
        singleNormal.broadLossMix = singleParallel.broadLossMix = 0.0f;
        pairedNormal.broadLossMix = pairedParallel.broadLossMix = 0.0f;

        double maxErr = 0.0;
        const float smoothing = engine->delaySmoothing_;
        for (int sample = 0; sample < 512; ++sample)
        {
            const float nSingle = singleNormal.advance(smoothing, 1.0f);
            const float pSingle = singleParallel.advance(smoothing, 1.0f);
            float nPaired = 0.0f, pPaired = 0.0f;
            AculeleEngine::StringLoop::advancePair(
                pairedNormal, pairedParallel, smoothing, 1.0f, nPaired, pPaired);
            maxErr = std::max({ maxErr,
                std::abs(static_cast<double>(nSingle) - static_cast<double>(nPaired)),
                std::abs(static_cast<double>(pSingle) - static_cast<double>(pPaired)) });
            singleNormal.write(nSingle * 0.99f);
            singleParallel.write(pSingle * 0.99f);
            pairedNormal.write(nPaired * 0.99f);
            pairedParallel.write(pPaired * 0.99f);
        }
        return maxErr;
    }
};
} // namespace aculele

namespace
{
using Access = aculele::AculeleEngineTestAccess;
constexpr double kPi = 3.14159265358979323846;
int failures = 0;

void check(bool condition, const char* what)
{
    if (!condition)
    {
        ++failures;
        std::fprintf(stderr, "FAIL %s\n", what);
    }
}

double harmonicMagnitude(const std::vector<double>& wave, int harmonic)
{
    const int n = static_cast<int>(wave.size());
    double re = 0.0, im = 0.0;
    for (int k = 0; k < n; ++k)
    {
        const double angle = 2.0 * kPi * static_cast<double>(harmonic * k) / static_cast<double>(n);
        re += wave[static_cast<std::size_t>(k)] * std::cos(angle);
        im += wave[static_cast<std::size_t>(k)] * std::sin(angle);
    }
    return std::hypot(re, im) / static_cast<double>(n);
}

void testPickBendingProfile()
{
    // Zero width disables the correction identically.
    const protocodus::dsp::pickups::PickBendingProfile zeroProfile(0.02, 0.0);
    for (double phase : { -0.5, -0.1, 0.0, 0.25, 0.5 })
        check(zeroProfile.Corner(phase) == 0.0,
              "PickBendingProfile returns zero when width is zero");

    // Periodicity, symmetry, positivity, unimodality, and exact Green integral.
    constexpr double sigma = 0.015;
    constexpr double width = 0.025;
    const protocodus::dsp::pickups::PickBendingProfile profile(sigma, width);
    check(std::abs(profile.Corner(0.13) - profile.Corner(-0.13)) < 1.0e-15,
          "PickBendingProfile corner is even-symmetric");
    check(std::abs(profile.Corner(0.13) - profile.Corner(1.13)) < 1.0e-15
        && std::abs(profile.Corner(-0.27) - profile.Corner(0.73)) < 1.0e-15,
          "PickBendingProfile corner is 1-periodic");
    check(profile.Corner(0.0) > profile.Corner(0.05)
        && profile.Corner(0.05) > profile.Corner(0.2)
        && profile.Corner(0.2) > profile.Corner(0.5)
        && profile.Corner(0.5) >= 0.0,
          "PickBendingProfile corner is positive and decreases away from zero");

    constexpr int grid = 1024;
    double dcSum = 0.0;
    std::array<double, 5> cosineIntegral {};
    for (int j = 0; j < grid; ++j)
    {
        const double phase = static_cast<double>(j) / static_cast<double>(grid);
        const double value = profile.Corner(phase);
        check(std::isfinite(value), "PickBendingProfile corner value is finite");
        dcSum += value;
        for (std::size_t n = 1; n < cosineIntegral.size(); ++n)
            cosineIntegral[n] += value * std::cos(2.0 * kPi * static_cast<double>(n) * phase);
    }
    const double mean = dcSum / static_cast<double>(grid);
    check(std::abs(mean - width * width) < 1.0e-12,
          "PickBendingProfile periodic integral equals width^2");
    double dipoleDcSum = 0.0;
    for (int j = 0; j < grid; ++j)
    {
        const double phase = static_cast<double>(j) / static_cast<double>(grid);
        dipoleDcSum += profile.Corner(phase - 0.13) - profile.Corner(phase - 0.87);
    }
    check(std::abs(dipoleDcSum / static_cast<double>(grid)) < 1.0e-14,
          "PickBendingProfile opposite-corner correction adds zero DC");
    for (std::size_t n = 1; n < cosineIntegral.size(); ++n)
    {
        const double harmonic = cosineIntegral[n] / static_cast<double>(grid);
        const double kn = 2.0 * kPi * static_cast<double>(n);
        const double expected = (width * width * std::exp(-0.5 * kn * kn * sigma * sigma))
                              / (1.0 + kn * kn * width * width);
        check(std::abs(harmonic - expected) < 1.0e-11,
              "PickBendingProfile Fourier modes match screened Gaussian Green kernel");
    }

    // Exercise the asymptotic scaledErfc branch (x >= 26.0) when sigma >> width.
    const protocodus::dsp::pickups::PickBendingProfile broadSigma(0.08, 0.001);
    const double peak = broadSigma.Corner(0.0);
    const double tail = broadSigma.Corner(0.45);
    check(std::isfinite(peak) && peak > 0.0 && std::isfinite(tail) && tail >= 0.0,
          "PickBendingProfile stays finite in asymptotic scaledErfc regime");
}

void testEngineWiringAndComplianceLaw()
{
    // 1. Real noteOn wiring check: verify pick && modes == 1 applies the
    // correction through AculeleEngine::noteOn, while harmonic plucks (modes > 1)
    // and pad strokes (Thumb downstroke, !pick) do not.
    for (auto picking : { aculele::PickingTechnique::Pick,
                          aculele::PickingTechnique::Finger,
                          aculele::PickingTechnique::Thumb })
    {
        auto engine = std::make_unique<aculele::AculeleEngine>();
        aculele::EngineParameters parameters;
        parameters.shape = aculele::BodyShape::Tenor;
        parameters.strings = aculele::StringMaterial::Fluorocarbon;
        parameters.picking = picking;
        engine->setParameters(parameters);
        engine->prepare(48000.0, 256);
        engine->setStringPerChannelMode(true);
        engine->noteOn(84, 0.9f, 4);

        const auto realLine = Access::readLoopLine(*engine, 3);
        const auto noBendLine = Access::noteOnLineWithoutBending(
            picking, 84, 0.9f, 4, 3, 1);
        check(realLine.size() == noBendLine.size() && !realLine.empty(),
              "Real noteOn and unbent baseline have matching delay length");

        double maxDiff = 0.0;
        for (std::size_t i = 0; i < realLine.size(); ++i)
            maxDiff = std::max(maxDiff, std::abs(realLine[i] - noBendLine[i]));

        if (picking == aculele::PickingTechnique::Thumb)
        {
            check(maxDiff == 0.0,
                  "Thumb downstroke (!pick) leaves release shape unchanged");
        }
        else
        {
            check(maxDiff > 1.0e-4,
                  "Real noteOn (Pick and Finger nail) applies PickBendingProfile");
            const double h5WithB = harmonicMagnitude(realLine, 5);
            const double h5NoB = harmonicMagnitude(noBendLine, 5);
            check(h5WithB < h5NoB,
                  "Real noteOn attenuates upper-partial energy via bending compliance");
        }

        // Verify audio render remains finite and audible.
        std::array<float, 256> left {}, right {};
        double maxAbs = 0.0;
        for (int block = 0; block < 20; ++block)
        {
            engine->process(left.data(), right.data(), 256);
            for (int i = 0; i < 256; ++i)
            {
                check(std::isfinite(left[i]) && std::isfinite(right[i]),
                      "High-fret pluck audio output is finite");
                maxAbs = std::max({ maxAbs, static_cast<double>(std::abs(left[i])),
                                    static_cast<double>(std::abs(right[i])) });
            }
        }
        check(maxAbs > 1.0e-4 && maxAbs < 2.0,
              "High-fret pluck audio output is bounded and audible");
    }

    // Harmonic pluck (modes == 2) must skip PickBendingProfile even under Pick.
    {
        auto engine = std::make_unique<aculele::AculeleEngine>();
        aculele::EngineParameters parameters;
        parameters.shape = aculele::BodyShape::Tenor;
        parameters.strings = aculele::StringMaterial::Fluorocarbon;
        parameters.picking = aculele::PickingTechnique::Pick;
        engine->setParameters(parameters);
        engine->prepare(48000.0, 256);
        engine->setStringPerChannelMode(true);
        Access::startHarmonicNote(*engine, 3, 2, 69, 0.9f, 4);

        const auto realHarmonic = Access::readLoopLine(*engine, 3);
        const auto noBendHarmonic = Access::noteOnLineWithoutBending(
            aculele::PickingTechnique::Pick, 69, 0.9f, 4, 3, 2);
        double maxDiff = 0.0;
        for (std::size_t i = 0; i < realHarmonic.size(); ++i)
            maxDiff = std::max(maxDiff, std::abs(realHarmonic[i] - noBendHarmonic[i]));
        check(maxDiff == 0.0,
              "Harmonic Pick pluck (modes > 1) skips PickBendingProfile");
    }

    // 2. Quantitative Fourier ratio 1/(1 + B * frameScale^2 * n^2) and DC invariance
    // on the pure rest-displacement waveform (releaseShare = 0, slipPole = 0)
    // and on applyPickBendingCompliance with slipPole = 0 and slipPole > 0.
    {
        auto engine = std::make_unique<aculele::AculeleEngine>();
        aculele::EngineParameters parameters;
        parameters.shape = aculele::BodyShape::Tenor;
        parameters.strings = aculele::StringMaterial::Fluorocarbon;
        parameters.picking = aculele::PickingTechnique::Pick;
        engine->setParameters(parameters);
        engine->prepare(48000.0, 256);
        engine->setStringPerChannelMode(true);
        engine->noteOn(84, 0.9f, 4);

        const double B = Access::inharmonicity(*engine, 3);
        const double scale = Access::frameScale(*engine, 3);
        check(B > 0.0, "High-fret fluorocarbon A string has positive inharmonicity B");

        const auto withB = Access::renderWritePickReleaseZeroShare(*engine, 3, true);
        const auto withoutB = Access::renderWritePickReleaseZeroShare(*engine, 3, false);
        check(std::abs(withB[0]) < 1.0e-7 && std::abs(withoutB[0]) < 1.0e-7,
              "writePickRelease preserves zero endpoint at bridge");

        for (int n = 1; n <= 6; ++n)
        {
            const double magWithB = harmonicMagnitude(withB, n);
            const double magNoB = harmonicMagnitude(withoutB, n);
            const double observedRatio = magWithB / magNoB;
            const double expectedRatio = 1.0 / (1.0 + B * scale * scale
                * static_cast<double>(n * n));
            check(std::abs(observedRatio - expectedRatio) < 2.0e-3,
                  "writePickRelease harmonics match 1 / (1 + B * frameScale^2 * n^2)");
        }

        // applyPickBendingCompliance (releaseShare == 0 path) with slipPole == 0
        // matches the exact 1/(1 + B * frameScale^2 * n^2) harmonic ratio, and
        // with slipPole > 0 re-warms cleanly and attenuates upper harmonics.
        const auto applyWithB0 = Access::renderApplyPickBendingCompliance(*engine, 3, true, 0.0);
        const auto applyNoB0 = Access::renderApplyPickBendingCompliance(*engine, 3, false, 0.0);
        for (int n = 1; n <= 6; ++n)
        {
            const double observedRatio = harmonicMagnitude(applyWithB0, n)
                / harmonicMagnitude(applyNoB0, n);
            const double expectedRatio = 1.0 / (1.0 + B * scale * scale
                * static_cast<double>(n * n));
            check(std::abs(observedRatio - expectedRatio) < 2.0e-3,
                  "applyPickBendingCompliance harmonics match 1 / (1 + B * frameScale^2 * n^2)");
        }

        const auto applyWithBSlip = Access::renderApplyPickBendingCompliance(*engine, 3, true, 0.05);
        const auto applyNoBSlip = Access::renderApplyPickBendingCompliance(*engine, 3, false, 0.05);
        for (std::size_t i = 0; i < applyWithBSlip.size(); ++i)
            check(std::isfinite(applyWithBSlip[i]),
                  "applyPickBendingCompliance with slipPole > 0 produces finite samples");
        check(harmonicMagnitude(applyWithBSlip, 5) < harmonicMagnitude(applyNoBSlip, 5),
              "applyPickBendingCompliance with slipPole > 0 attenuates upper harmonics");
    }

    // 3. Double2 advancePair parity with single-loop advance at both native 48 kHz
    // and remapped 96 kHz rates.
    for (double rate : { 48000.0, 96000.0 })
    {
        const double err = Access::advancePairParityError(rate);
        check(err < 1.0e-6,
              "StringLoop::advancePair matches single-loop StringLoop::advance");
    }
}
} // namespace

int main()
{
    testPickBendingProfile();
    testEngineWiringAndComplianceLaw();
    std::printf("pick bending profile: failures=%d\n", failures);
    return failures == 0 ? 0 : 1;
}
