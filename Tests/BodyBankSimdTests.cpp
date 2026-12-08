// BodyBank SIMD dispatch parity: compares BodyBank::render against a scalar
// reference on every platform and, on x86-64 hosts with AVX2/FMA3 (or Rosetta
// with ROSETTA_ADVERTISE_AVX=1), exercises tiers 1 (SSE2), 2 (AVX2 no-FMA),
// and 3 (AVX2+FMA3) directly for bit-identical mode states and <= -130 dB RMS
// output parity.

#include "DSP/AculeleEngine.h"
#include "DSP/AculelePresets.h"
#include "ProtocodusDSP/Math/CpuFeatures.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

namespace aculele
{
struct AculeleEngineTestAccess
{
    using BodyBank = AculeleEngine::BodyBank;
    using BodyOutput = AculeleEngine::BodyOutput;

    static BodyBank makeOddTailBank(AculeleEngine& engine)
    {
        auto bank = engine.bodyBank_;
        bank.reset();
        // Odd soundingOrdered (61) and odd count (75) exercise 8-wide pairs,
        // remaining 4-wide groups, partial tails, resting runs, unheard skips,
        // and 16-sample subnormal flushes across non-8-multiple sizes.
        bank.soundingOrdered = 61;
        bank.ordered = 68;
        bank.count = 75;
        bank.soundingCount = 75;
        bank.real[2] = 0.5e-30f;
        bank.imaginary[9] = -0.5e-30f;
        bank.momentReal[60] = 1.0e-30f;
        bank.momentImaginary[74] = 0.25e-30f;
        return bank;
    }

    static bool statesBitEqual(const BodyBank& a, const BodyBank& b) noexcept
    {
        return std::memcmp(a.real.data(), b.real.data(), sizeof(a.real)) == 0
            && std::memcmp(a.imaginary.data(), b.imaginary.data(), sizeof(a.imaginary)) == 0
            && std::memcmp(a.momentReal.data(), b.momentReal.data(), sizeof(a.momentReal)) == 0
            && std::memcmp(a.momentImaginary.data(), b.momentImaginary.data(), sizeof(a.momentImaginary)) == 0;
    }

    static void scalarRenderStep(BodyBank& bank, float force, float moment,
                                 float& outLeft, float& outRight) noexcept
    {
        if (bank.silent && force == 0.0f && moment == 0.0f)
        {
            outLeft = 0.0f;
            outRight = 0.0f;
            return;
        }
        bank.silent = false;
        const bool flushing = ++bank.flushPhase >= BodyBank::flushPeriod;
        if (flushing)
            bank.flushPhase = 0;
        float left = 0.0f;
        float right = 0.0f;
        for (int index = 0; index < bank.count; ++index)
        {
            if (index >= bank.soundingOrdered && index < bank.ordered)
                continue;
            const auto slot = static_cast<std::size_t>(index);
            if (bank.groupKind[slot / BodyBank::lanes] == BodyBank::unheardGroup)
                continue;
            const float nextReal = force + bank.poleReal[slot] * bank.real[slot]
                - bank.poleImaginary[slot] * bank.imaginary[slot];
            const float nextImaginary = bank.poleImaginary[slot] * bank.real[slot]
                + bank.poleReal[slot] * bank.imaginary[slot];
            const float nextMomentReal = moment + bank.poleReal[slot] * bank.momentReal[slot]
                - bank.poleImaginary[slot] * bank.momentImaginary[slot];
            const float nextMomentImaginary = bank.poleImaginary[slot] * bank.momentReal[slot]
                + bank.poleReal[slot] * bank.momentImaginary[slot];
            left += 2.0f * (bank.leftReal[slot] * nextReal
                - bank.leftImaginary[slot] * nextImaginary
                + bank.leftMomentReal[slot] * nextMomentReal
                - bank.leftMomentImaginary[slot] * nextMomentImaginary);
            right += 2.0f * (bank.rightReal[slot] * nextReal
                - bank.rightImaginary[slot] * nextImaginary
                + bank.rightMomentReal[slot] * nextMomentReal
                - bank.rightMomentImaginary[slot] * nextMomentImaginary);
            bank.real[slot] = nextReal;
            bank.imaginary[slot] = nextImaginary;
            bank.momentReal[slot] = nextMomentReal;
            bank.momentImaginary[slot] = nextMomentImaginary;
        }
        if (flushing)
        {
            const auto flush = [] (float value)
            {
                return std::abs(value) < 1.0e-30f ? 0.0f : value;
            };
            for (int index = 0; index < bank.count; ++index)
            {
                const auto slot = static_cast<std::size_t>(index);
                bank.real[slot] = flush(bank.real[slot]);
                bank.imaginary[slot] = flush(bank.imaginary[slot]);
                bank.momentReal[slot] = flush(bank.momentReal[slot]);
                bank.momentImaginary[slot] = flush(bank.momentImaginary[slot]);
            }
        }
        BodyOutput filtered { left, right, right };
        bank.captureFilter.render(filtered);
        outLeft = filtered.left;
        outRight = filtered.right;
    }

#if (defined(__x86_64__) || defined(_M_X64)) && (defined(__clang__) || defined(__GNUC__))
    static std::uint8_t simdTier(const AculeleEngine& engine) noexcept
    {
        return engine.bodyBank_.simdTier;
    }

    static void setSimdTier(AculeleEngine& engine, std::uint8_t tier) noexcept
    {
        engine.bodyBank_.simdTier = tier;
        engine.fadingBodyBank_.simdTier = tier;
    }

    static void runTierBank(AculeleEngine& engine, std::uint8_t tier,
                            std::vector<float>& out, BodyBank& finalBank)
    {
        finalBank = makeOddTailBank(engine);
        finalBank.simdTier = tier;
        constexpr int samples = 2000;
        out.resize(samples * 2);
        for (int n = 0; n < samples; ++n)
        {
            const float f = (n < 10) ? (n == 0 ? 1.0f : -0.3f / static_cast<float>(n)) : 0.0f;
            const float m = (n < 10) ? (n == 1 ? 0.5f : 0.1f / static_cast<float>(n + 1)) : 0.0f;
            const auto res = finalBank.render(f, m);
            out[static_cast<std::size_t>(2 * n)] = res.left;
            out[static_cast<std::size_t>(2 * n + 1)] = res.right;
        }
    }
#endif
};
} // namespace aculele

namespace
{
using Access = aculele::AculeleEngineTestAccess;

double rmsDifferenceDb(const std::vector<float>& a, const std::vector<float>& b)
{
    double sumSqA = 0.0;
    double sumSqDiff = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i)
    {
        const double va = static_cast<double>(a[i]);
        const double vb = static_cast<double>(b[i]);
        const double diff = va - vb;
        sumSqA += va * va;
        sumSqDiff += diff * diff;
    }
    if (sumSqDiff == 0.0)
        return -200.0;
    if (sumSqA == 0.0)
        return 0.0;
    return 10.0 * std::log10(sumSqDiff / sumSqA);
}

#if (defined(__x86_64__) || defined(_M_X64)) && (defined(__clang__) || defined(__GNUC__))
void renderPresetWithTier(int presetIndex, std::uint8_t tier,
                          std::vector<float>& out)
{
    auto engine = std::make_unique<aculele::AculeleEngine>();
    engine->prepare(48000.0, 256);
    auto params = aculele::engineParameters(
        aculele::factoryPresets[static_cast<std::size_t>(presetIndex)]);
    engine->setParameters(params);
    engine->reset();
    Access::setSimdTier(*engine, tier);

    constexpr int totalSamples = 48000;
    constexpr int blockSize = 256;
    std::vector<float> left(totalSamples), right(totalSamples);
    for (int offset = 0; offset < totalSamples; offset += blockSize)
    {
        if (offset == 0)
        {
            engine->noteOn(60, 0.9f);
            engine->noteOn(64, 0.85f);
            engine->noteOn(67, 0.8f);
            engine->noteOn(69, 0.95f);
        }
        else if (offset == 12288)
        {
            engine->noteOn(62, 0.9f);
            engine->noteOn(65, 0.85f);
        }
        else if (offset == 24576)
        {
            params.shape = aculele::BodyShape::Soprano;
            params.bodyMaterial = aculele::BodyMaterial::Cedar;
            engine->setParameters(params);
            Access::setSimdTier(*engine, tier);
            engine->noteOn(69, 1.0f);
            engine->noteOn(72, 0.9f);
        }
        engine->process(left.data() + offset, right.data() + offset, blockSize);
    }
    out.resize(totalSamples * 2);
    for (int i = 0; i < totalSamples; ++i)
    {
        out[static_cast<std::size_t>(2 * i)] = left[static_cast<std::size_t>(i)];
        out[static_cast<std::size_t>(2 * i + 1)] = right[static_cast<std::size_t>(i)];
    }
}
#endif
} // namespace

int main()
{
    int failures = 0;
    auto engine = std::make_unique<aculele::AculeleEngine>();
    engine->prepare(48000.0, 256);
    engine->setParameters(aculele::engineParameters(aculele::factoryPresets[0]));

    // 1. Scalar reference parity on all architectures.
    {
        auto bank = Access::makeOddTailBank(*engine);
        auto scalar = bank;
        constexpr int samples = 2000;
        std::vector<float> bankOut(samples * 2), scalarOut(samples * 2);
        for (int n = 0; n < samples; ++n)
        {
            const float f = (n < 10) ? (n == 0 ? 1.0f : -0.3f / static_cast<float>(n)) : 0.0f;
            const float m = (n < 10) ? (n == 1 ? 0.5f : 0.1f / static_cast<float>(n + 1)) : 0.0f;
            const auto out = bank.render(f, m);
            bankOut[static_cast<std::size_t>(2 * n)] = out.left;
            bankOut[static_cast<std::size_t>(2 * n + 1)] = out.right;
            Access::scalarRenderStep(scalar, f, m,
                                     scalarOut[static_cast<std::size_t>(2 * n)],
                                     scalarOut[static_cast<std::size_t>(2 * n + 1)]);
        }
        const double diffDb = rmsDifferenceDb(scalarOut, bankOut);
        std::printf("BodyBank vs scalar reference: %.2f dB\n", diffDb);
        if (!(diffDb <= -130.0))
        {
            std::fprintf(stderr, "FAIL BodyBank vs scalar reference: %.2f dB\n", diffDb);
            ++failures;
        }
    }

#if (defined(__x86_64__) || defined(_M_X64)) && (defined(__clang__) || defined(__GNUC__))
    const std::uint8_t probedTier = Access::simdTier(*engine);
    if (probedTier == 0)
    {
        std::fprintf(stderr, "FAIL AculeleEngine did not probe BodyBank SIMD tier at setup\n");
        ++failures;
    }

    const bool hasAvx2 = protocodus::dsp::math::HasAvx2();
#if defined(__clang__)
    const bool hasFma = protocodus::dsp::math::HasAvx2Fma();
#else
    const bool hasFma = false;
#endif
    std::printf("x86-64 capabilities: HasAvx2=%d HasAvx2Fma=%d tier=%u\n",
                hasAvx2 ? 1 : 0, hasFma ? 1 : 0, static_cast<unsigned>(probedTier));

    if (hasAvx2)
    {
        std::vector<float> sseOut, avxOut;
        Access::BodyBank sseBank, avxBank;
        Access::runTierBank(*engine, 1, sseOut, sseBank);
        Access::runTierBank(*engine, 2, avxOut, avxBank);
        const double db = rmsDifferenceDb(sseOut, avxOut);
        std::printf("Direct BodyBank AVX2 vs SSE2: %.2f dB\n", db);
        if (!Access::statesBitEqual(sseBank, avxBank))
        {
            std::fprintf(stderr, "FAIL Direct BodyBank AVX2 mode states differ from SSE2\n");
            ++failures;
        }
        if (!(db <= -130.0))
        {
            std::fprintf(stderr, "FAIL Direct BodyBank AVX2 parity: %.2f dB\n", db);
            ++failures;
        }
        for (int preset : { 0, 1, 2, 5 })
        {
            std::vector<float> pSse, pAvx;
            renderPresetWithTier(preset, 1, pSse);
            renderPresetWithTier(preset, 2, pAvx);
            const double pdb = rmsDifferenceDb(pSse, pAvx);
            std::printf("Preset %d AVX2 vs SSE2: %.2f dB\n", preset, pdb);
            if (!(pdb <= -130.0))
            {
                std::fprintf(stderr, "FAIL Preset %d AVX2 parity: %.2f dB\n", preset, pdb);
                ++failures;
            }
        }
    }

    if (hasFma)
    {
        std::vector<float> sseOut, fmaOut;
        Access::BodyBank sseBank, fmaBank;
        Access::runTierBank(*engine, 1, sseOut, sseBank);
        Access::runTierBank(*engine, 3, fmaOut, fmaBank);
        const double db = rmsDifferenceDb(sseOut, fmaOut);
        std::printf("Direct BodyBank AVX2+FMA3 vs SSE2: %.2f dB\n", db);
        if (!Access::statesBitEqual(sseBank, fmaBank))
        {
            std::fprintf(stderr, "FAIL Direct BodyBank AVX2+FMA3 mode states differ from SSE2\n");
            ++failures;
        }
        if (!(db <= -130.0))
        {
            std::fprintf(stderr, "FAIL Direct BodyBank AVX2+FMA3 parity: %.2f dB\n", db);
            ++failures;
        }
        for (int preset : { 0, 1, 2, 5 })
        {
            std::vector<float> pSse, pFma;
            renderPresetWithTier(preset, 1, pSse);
            renderPresetWithTier(preset, 3, pFma);
            const double pdb = rmsDifferenceDb(pSse, pFma);
            std::printf("Preset %d AVX2+FMA3 vs SSE2: %.2f dB\n", preset, pdb);
            if (!(pdb <= -130.0))
            {
                std::fprintf(stderr, "FAIL Preset %d AVX2+FMA3 parity: %.2f dB\n", preset, pdb);
                ++failures;
            }
        }
    }
#endif

    return failures == 0 ? 0 : 1;
}
