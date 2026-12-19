// A decoupled string in the default engine never gains energy.
//
// A plucked string decoupled from the bridge, with its neighbours' sympathy
// off, has nothing to feed it: only its own losses act after the release, so
// its stored energy can only fall. Mechanism E, the tension bloom, broke
// that. It modulates the loop's length with the string's own stretch, and
// 1.0.0 drove it through a resonator tuned to the frequency that drives it,
// which answered a quarter-cycle late and pumped the string as a parametric
// drive does: a G4 on the Tenor's fluorocarbon string, Pick, velocity 127,
// held its energy for 0.2 s and rose in three 25 ms steps. The bloom applied
// in phase with the string's mean stretch (AculeleEngine::applyTensionBloom)
// pumps less but still does - the G4 on the Concert's and the Soprano's
// fluorocarbon string rises - so E is off by default (PerformanceRealism.h).
// These notes keep a bloom, or anything else, from coming back on by
// default while it adds energy.
//
// The energy proxy is the string's slope energy: over one period of each
// polarisation's loop, the sum of the squared differences of adjacent line
// samples, which is the transverse potential energy of the travelling waves
// up to a constant. It is sampled at every block and averaged over 25 ms
// windows. From the second window on (the release has ended inside the
// first), no window may stand above the one before it. The proxy leaves out
// the energy held in the loop filters' states, and on some notes (an F#4 or
// F#5 on nylon) it rises by up to 0.16 dB with the bloom off; these notes
// were chosen where it does not, so their limit can be zero.

#include "DSP/AculeleEngine.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

namespace aculele
{
struct AculeleEngineTestAccess
{
    static double slopeEnergy(const AculeleEngine& engine, int string)
    {
        const auto& voice = engine.voices_[static_cast<std::size_t>(string)];
        double energy = 0.0;
        for (const auto& loop : voice.loops)
        {
            const auto mask = static_cast<unsigned>(loop.delay.size()) - 1u;
            const int period = static_cast<int>(loop.currentDelay);
            float previous = loop.delay[static_cast<unsigned>(loop.writeIndex - 1 - period) & mask];
            for (int k = period - 1; k >= 0; --k)
            {
                const float wave = loop.delay[static_cast<unsigned>(loop.writeIndex - 1 - k) & mask];
                const double step = static_cast<double>(wave) - static_cast<double>(previous);
                energy += step * step;
                previous = wave;
            }
        }
        return energy;
    }
};
} // namespace aculele

namespace
{
using Access = aculele::AculeleEngineTestAccess;
int failures = 0;

void check(bool ok, const char* what)
{
    if (!ok)
    {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

// A lossy string's energy may not rise from one 25 ms window to the next at
// all. With the bloom off, every window of these notes at these rates stands
// at least 0.10 dB under the one before it; 1.0.0's bloom rose 0.13-0.30 dB
// on the Tenor's G4, and the in-phase bloom 0.4-3.6 dB on the Concert's and
// the Soprano's.
constexpr double windowRiseLimitDb = 0.0;
constexpr double windowSeconds = 0.025;
constexpr int windowCount = 40; // one second

struct Case
{
    const char* name;
    aculele::BodyShape shape;
    aculele::StringMaterial strings;
    aculele::PickingTechnique picking;
    int note;
};

// The largest window-to-window rise from the second window on, in dB.
double largestRiseDb(const Case& c, double rate)
{
    constexpr int block = 64;
    aculele::EngineParameters parameters;
    parameters.shape = c.shape;
    parameters.strings = c.strings;
    parameters.picking = c.picking;
    parameters.room = 0.0f;
    parameters.detune = 0.0f;
    auto engine = std::make_unique<aculele::AculeleEngine>();
    engine->setParameters(parameters);
    engine->prepare(rate, block);
    engine->setParameters(parameters);
    engine->setBridgeCouplingEnabled(false);
    engine->setSympatheticStringsEnabled(false);

    std::vector<float> left(block), right(block);
    for (int i = 0; i < 20; ++i)
        engine->process(left.data(), right.data(), block);
    engine->noteOn(c.note, 1.0f);

    const int windowSamples = static_cast<int>(std::lround(windowSeconds * rate));
    std::vector<double> sums(windowCount, 0.0);
    std::vector<int> counts(windowCount, 0);
    int string = -1;
    for (int position = 0; position < windowCount * windowSamples; position += block)
    {
        engine->process(left.data(), right.data(), block);
        if (string < 0)
            string = engine->heldString(c.note, 1);
        if (string < 0)
            continue;
        const double energy = Access::slopeEnergy(*engine, string);
        if (!std::isfinite(energy))
            return 1.0e9;
        const int window = (position + block) / windowSamples;
        if (window < windowCount)
        {
            sums[static_cast<std::size_t>(window)] += energy;
            ++counts[static_cast<std::size_t>(window)];
        }
    }
    if (string < 0)
        return 1.0e9;
    double largest = -1.0e9;
    for (int window = 2; window < windowCount; ++window)
    {
        const auto now = static_cast<std::size_t>(window);
        const auto before = now - 1u;
        if (counts[now] == 0 || counts[before] == 0)
            return 1.0e9;
        const double rise = 10.0 * std::log10((sums[now] / counts[now] + 1.0e-300)
                                              / (sums[before] / counts[before] + 1.0e-300));
        largest = std::max(largest, rise);
    }
    return largest;
}
} // namespace

int main()
{
    using aculele::BodyShape;
    using aculele::PickingTechnique;
    using aculele::StringMaterial;
    const Case cases[] = {
        { "G4 Tenor fluorocarbon Pick", BodyShape::Tenor, StringMaterial::Fluorocarbon, PickingTechnique::Pick, 67 },
        { "G4 Concert fluorocarbon Pick", BodyShape::Concert, StringMaterial::Fluorocarbon, PickingTechnique::Pick, 67 },
        { "G4 Soprano fluorocarbon Pick", BodyShape::Soprano, StringMaterial::Fluorocarbon, PickingTechnique::Pick, 67 },
        { "C4 Concert nylon Pick", BodyShape::Concert, StringMaterial::Nylon, PickingTechnique::Pick, 60 },
        { "A5 Soprano nylon Pick", BodyShape::Soprano, StringMaterial::Nylon, PickingTechnique::Pick, 81 },
        { "C4 Tenor fluorocarbon Finger", BodyShape::Tenor, StringMaterial::Fluorocarbon, PickingTechnique::Finger, 60 },
    };
    const double rates[] = { 44100.0, 48000.0, 96000.0 };
    char message[256];
    for (const auto& c : cases)
        for (const double rate : rates)
        {
            const double rise = largestRiseDb(c, rate);
            std::printf("%-30s %6.0f Hz largest 25 ms rise %+.4f dB\n", c.name, rate, rise);
            std::snprintf(message, sizeof message,
                          "%s at %.0f Hz: a decoupled string's energy rose %+.4f dB in 25 ms (limit %+.2f)",
                          c.name, rate, rise, windowRiseLimitDb);
            check(rise <= windowRiseLimitDb, message);
        }
    if (failures != 0)
    {
        std::fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    std::puts("decoupled strings only lose energy: ok");
    return 0;
}
