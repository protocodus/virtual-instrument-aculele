// Where a note lands when another came before it.
//
// A sequencer ends a note on the sample the next one starts. The Performer
// lets the held keys of that sample come up before its Note Ons
// (Performer::flushNoteGroup), so the new notes find the strings a player's
// lifted fingers leave free: chords back to back keep all four strings, and
// a line stays in position instead of hopping to strings still held. A
// zero-length note, a key struck again and a connected gesture's source
// keep their order.
//
// A hand with no fretted note in memory starts in first position
// (AculeleEngine::chooseString), so a line around the open strings stays low
// on the neck.
//
// Everything plays on channel 1 at velocity 90 through the Performer, 48 kHz
// and 256-sample blocks, with the default controls and the named technique.
// The strings are read 0.2 s after each stroke.

#include "DSP/AculelePerformer.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

namespace aculele
{
struct AculeleEngineTestAccess
{
    static std::uint64_t lastPluck(const AculeleEngine& engine, int string)
    {
        return engine.voices_[static_cast<std::size_t>(string)].lastPluckSample;
    }
    static float releaseSeconds(const AculeleEngine& engine, int string)
    {
        return engine.voices_[static_cast<std::size_t>(string)].releaseSeconds;
    }
};
}

namespace
{
constexpr double rate = 48000.0;
constexpr int block = 256;

int failures = 0;

void check(bool condition, const char* what)
{
    if (! condition)
    {
        std::fprintf(stderr, "FAIL %s\n", what);
        ++failures;
    }
}

struct Player
{
    std::unique_ptr<aculele::Performer> performer = std::make_unique<aculele::Performer>();
    std::vector<float> left = std::vector<float>(block), right = std::vector<float>(block);

    explicit Player(aculele::PickingTechnique picking,
                    aculele::Tuning tuning = aculele::Tuning::Standard)
    {
        aculele::EngineParameters parameters;
        parameters.picking = picking;
        parameters.tuning = tuning;
        performer->setParameters(parameters);
        performer->prepare(rate, block);
        performer->setParameters(parameters);
    }

    // Key-ups, controllers and Note Ons on one sample, in the order given.
    void send(const std::vector<std::array<std::uint8_t, 3>>& messages)
    {
        performer->beginBlock(left.data(), right.data(), block);
        for (const auto& message : messages)
            performer->handleMidi(0, message.data(), 3);
        performer->endBlock();
    }

    void play(double seconds)
    {
        for (int done = 0; done < static_cast<int>(seconds * rate); done += block)
            send({});
    }

    // The previous notes' key-ups and these notes' Note Ons on one sample,
    // or the key-ups a block earlier.
    void change(const std::vector<int>& from, const std::vector<int>& to, bool gap)
    {
        std::vector<std::array<std::uint8_t, 3>> messages;
        for (const int note : from)
            messages.push_back({ 0x80, static_cast<std::uint8_t>(note), 64 });
        if (gap)
        {
            send(messages);
            messages.clear();
        }
        for (const int note : to)
            messages.push_back({ 0x90, static_cast<std::uint8_t>(note), 90 });
        send(messages);
        play(0.2);
    }

    [[nodiscard]] aculele::AculeleEngine::StringActivity string(int index) const
    {
        return performer->engine().getStringActivity()[static_cast<std::size_t>(index)];
    }

    // The held strings' frets, G C E A, as tab writes them: -1 for a string
    // no key or chord holds.
    [[nodiscard]] std::array<int, 4> frets() const
    {
        std::array<int, 4> result {};
        for (int index = 0; index < 4; ++index)
            result[static_cast<std::size_t>(index)]
                = string(index).keyDown ? string(index).fret : -1;
        return result;
    }

    // The string a lone held note sounds on, as string * 100 + fret.
    [[nodiscard]] int heldPlace(int note) const
    {
        for (int index = 0; index < 4; ++index)
            if (string(index).keyDown && string(index).midiNote == note)
                return index * 100 + string(index).fret;
        return -1;
    }
};
} // namespace

int main()
{
    using Technique = aculele::PickingTechnique;
    {
        // A delayed stroke belongs to the string's current owner. Replacing
        // its pitch before contact must cancel the old onset, whether that
        // string is silent or already ringing, and whether the replacement
        // arrives before or after the old pick's scheduled time.
        for (const bool alreadySounding : { false, true })
            for (const bool oldStrum : { false, true })
                for (const int replacementDelay : { 0, 512, 6144 })
                {
                    auto engine = std::make_unique<aculele::AculeleEngine>();
                    engine->prepare(rate, 64);
                    engine->setStringPerChannelMode(true);
                    std::array<float, 64> left {}, right {};
                    if (alreadySounding)
                        engine->noteOn(69, 0.7f, 4);
                    engine->process(left.data(), right.data(), 64);
                    engine->process(left.data(), right.data(), 64);
                    engine->beginStrum(4096);
                    engine->noteOn(69, 0.7f, 4, 4096, oldStrum);
                    for (int n = 0; n < 8; ++n)
                        engine->process(left.data(), right.data(), 64);
                    auto last = aculele::AculeleEngineTestAccess::lastPluck(*engine, 3);
                    int attacks = 0;
                    engine->noteOn(72, 0.8f, 4, replacementDelay);
                    // The superseded note's eventual key-up is not the new
                    // pitch's key-up and cannot cancel its pending contact.
                    engine->noteOff(69, 4);
                    for (int n = 0; n < 129; ++n)
                    {
                        const auto current = aculele::AculeleEngineTestAccess::lastPluck(*engine, 3);
                        if (current != last)
                        {
                            ++attacks;
                            check(current == static_cast<std::uint64_t>(640 + replacementDelay),
                                  "a replaced delayed note fired at the old contact time");
                            last = current;
                        }
                        const auto activity = engine->getStringActivity()[3];
                        check(activity.midiNote == 72 && activity.keyDown,
                              "a stale delayed stroke or key-up reclaimed a replaced string");
                        engine->process(left.data(), right.data(), 64);
                    }
                    check(attacks == 1, "a replaced delayed stroke did not sound exactly once");
                }
    }
    {
        // C, Am, F, G, C and Am again, each chord's keys up on the next one's
        // sample: the same full shapes as with the key-ups a block before.
        const std::vector<std::vector<int>> chords {
            { 60, 64, 67 }, { 60, 64, 69 }, { 60, 65, 69 },
            { 62, 67, 71 }, { 60, 64, 67 }, { 64, 69, 72 } };
        const std::array<std::array<int, 4>, 6> shapes {
            { { 0, 0, 0, 3 }, { 2, 0, 0, 0 }, { 2, 0, 1, 0 },
              { 0, 2, 3, 2 }, { 0, 0, 0, 3 }, { 2, 0, 0, 3 } } };
        for (const bool gap : { false, true })
        {
            Player player(Technique::Strum);
            std::vector<int> previous;
            for (std::size_t index = 0; index < chords.size(); ++index)
            {
                player.change(previous, chords[index], gap);
                const auto frets = player.frets();
                std::printf("%s chord %zu: %d %d %d %d\n", gap ? "gap " : "same",
                            index + 1, frets[0], frets[1], frets[2], frets[3]);
                check(frets == shapes[index], gap ? "a chord after a gap lost its shape"
                                                  : "a chord on its predecessor's key-ups lost its shape");
                previous = chords[index];
            }
        }
    }

    {
        // C4 to D5 legato, each key up as the next goes down: first
        // position, then up the A string, as a player fingers the scale.
        const std::array<int, 9> scale { 60, 62, 64, 65, 67, 69, 71, 72, 74 };
        const std::array<int, 9> places { 100, 102, 200, 201, 0, 300, 302, 303, 305 };
        Player player(Technique::Finger);
        std::vector<int> previous;
        for (std::size_t index = 0; index < scale.size(); ++index)
        {
            player.change(previous, { scale[index] }, false);
            std::printf("scale note %d: string %d fret %d\n", scale[index],
                        player.heldPlace(scale[index]) / 100, player.heldPlace(scale[index]) % 100);
            check(player.heldPlace(scale[index]) == places[index], "a scale note left first position");
            previous = { scale[index] };
        }
    }

    {
        // Lines around the open strings, each note's key up as the next goes
        // down: G4 A4 G4 E4 G4 then C5 B4 on Standard; C4 to C5 on Low G,
        // where the G3 string would reach D4 at its seventh fret; and C4 C5
        // B4 G4 A4 B4 C5 on Standard, whose open A leaves no fret in memory.
        struct Line { aculele::Tuning tuning; std::vector<int> notes, places; const char* name; };
        const std::array<Line, 3> lines { {
            { aculele::Tuning::Standard, { 67, 69, 67, 64, 67, 72, 71 },
              { 0, 300, 0, 200, 0, 303, 302 }, "an open-string line went up the neck" },
            { aculele::Tuning::LowG, { 60, 62, 64, 65, 67, 69, 71, 72 },
              { 100, 102, 200, 201, 203, 300, 302, 303 }, "a Low G scale left first position" },
            { aculele::Tuning::Standard, { 60, 72, 71, 67, 69, 71, 72 },
              { 100, 303, 302, 0, 300, 302, 303 }, "B4 after the open A went up the neck" } } };
        for (const auto& line : lines)
        {
            Player player(Technique::Finger, line.tuning);
            std::vector<int> previous;
            for (std::size_t index = 0; index < line.notes.size(); ++index)
            {
                player.change(previous, { line.notes[index] }, false);
                check(player.heldPlace(line.notes[index]) == line.places[index], line.name);
                previous = { line.notes[index] };
            }
        }
    }

    {
        // A zero-length note still sounds and is let go; a key that ends
        // where it starts again stays held, and its last key-up lets it go.
        Player player(Technique::Finger);
        player.send({ { 0x80, 60, 64 }, { 0x90, 60, 90 } });
        player.play(0.2);
        check(player.string(1).played && !player.string(1).keyDown,
              "a zero-length note stayed held or never sounded");
        player.change({}, { 64 }, false);
        player.change({ 64 }, { 64 }, false);
        player.change({ 64 }, { 64 }, false);
        check(player.heldPlace(64) == 200, "a repeated key left its string");
        player.send({ { 0x80, 64, 64 } });
        for (int index = 0; index < 4; ++index)
            check(!player.string(index).keyDown, "a repeated key stayed held");
    }

    {
        // A connected gesture (CC65 on, CC84 naming the source) whose
        // source's key comes up on the target's sample still refrets the
        // source's string: G4 to A4 hammers onto the G string's second fret,
        // where a new note would take the open A.
        Player player(Technique::Finger);
        player.send({ { 0xB0, 65, 127 }, { 0x90, 67, 90 } });
        player.play(0.2);
        player.send({ { 0xB0, 84, 67 }, { 0x80, 67, 64 }, { 0x90, 69, 90 } });
        player.play(0.2);
        check(player.heldPlace(69) == 2, "a hammer-on on its source's key-up was replucked");
        player.send({ { 0x80, 69, 64 } });
        for (int index = 0; index < 4; ++index)
            check(!player.string(index).keyDown, "a hammer-on left a string held");
    }

    {
        // A legato line (each key coming up within 150 ms of the next going
        // down) stays on the active string up to the 10th fret rather than
        // climbing past the 12th fret onto an open lower string; ringing
        // notes overlapped longer than 150 ms stay independent and keep
        // their strings.
        for (const bool enable : { true, false })
        {
            Player player(Technique::Finger, aculele::Tuning::LowG);
            auto realism = player.performer->engine().performanceRealism();
            realism.legatoLines = enable;
            player.performer->engine().setPerformanceRealism(realism);
            const std::array<int, 10> line { 64, 65, 67, 69, 71, 72, 74, 76, 77, 79 };
            int maxFret = 0;
            int prevNote = -1;
            for (const int note : line)
            {
                player.send({ { 0x90, static_cast<std::uint8_t>(note), 90 } });
                player.play(0.02);
                if (prevNote >= 0)
                    player.send({ { 0x80, static_cast<std::uint8_t>(prevNote), 64 } });
                player.play(0.23);
                const int place = player.heldPlace(note);
                check(place >= 0, "a legato line note found no string");
                if (place >= 0)
                    maxFret = std::max(maxFret, place % 100);
                prevNote = note;
            }
            player.send({ { 0x80, static_cast<std::uint8_t>(prevNote), 64 } });
            if (enable)
                check(maxFret <= 10, "a legato line left low position up the neck");
            else
                check(maxFret >= 12, "legatoLines off no longer climbs the neck");
        }
        {
            Player player(Technique::Finger, aculele::Tuning::LowG);
            player.send({ { 0x90, 60, 90 } });
            player.play(0.25);
            player.send({ { 0x90, 62, 90 } });
            player.play(0.22);
            player.send({ { 0x80, 60, 64 } });
            player.play(0.05);
            player.send({ { 0x90, 64, 90 } });
            player.play(0.05);
            check(player.heldPlace(62) >= 0 && player.heldPlace(64) >= 0,
                  "a ringing overlap longer than legatoOverlapSeconds took a held string");
            player.send({ { 0x80, 62, 64 }, { 0x80, 64, 64 } });
        }
    }

    {
        // Overlapped chord changes take the old chord's held strings to keep
        // the new chord in one hand; with chordChangeTakesHand off, the new
        // dyad spans six frets around the old held keys.
        for (const bool takesHand : { true, false })
        {
            Player player(Technique::Finger);
            auto realism = player.performer->engine().performanceRealism();
            realism.chordChangeTakesHand = takesHand;
            player.performer->engine().setPerformanceRealism(realism);
            player.send({ { 0x90, 61, 90 }, { 0x90, 65, 90 } });
            player.play(0.2);
            player.send({ { 0x90, 68, 90 }, { 0x90, 76, 90 } });
            player.play(0.08);
            const int place68 = player.heldPlace(68);
            const int place76 = player.heldPlace(76);
            check(place68 >= 0 && place76 >= 0, "an overlapped chord change dropped a note");
            const int span = std::abs(place76 % 100 - place68 % 100);
            if (takesHand)
                check(place68 == 204 && place76 == 307 && span <= 4
                          && player.heldPlace(65) < 0,
                      "chordChangeTakesHand did not fret the new chord in one hand");
            else
                check(span > 4 && player.heldPlace(65) >= 0,
                      "chordChangeTakesHand off did not leave the new chord stretched");
            player.send({ { 0x80, 61, 64 }, { 0x80, 65, 64 },
                          { 0x80, 68, 64 }, { 0x80, 76, 64 } });
            player.play(0.2);
            for (int index = 0; index < 4; ++index)
                check(!player.string(index).keyDown, "overlapped chord change left a string held");
        }
    }

    {
        // A rolled chord still forming (notes 10 ms apart, inside the 30 ms
        // chord window) refrets an already-sounded note and stops its vacated
        // string in 40 ms; with formingChordMovesSounded off it stays put.
        for (const bool movesSounded : { true, false })
        {
            Player player(Technique::Finger);
            auto realism = player.performer->engine().performanceRealism();
            realism.formingChordMovesSounded = movesSounded;
            player.performer->engine().setPerformanceRealism(realism);
            player.send({ { 0x90, 68, 90 } });
            player.play(0.01);
            player.send({ { 0x90, 76, 90 } });
            const int place68 = player.heldPlace(68);
            const int place76 = player.heldPlace(76);
            if (movesSounded)
                check(place68 == 204 && place76 == 307
                          && std::abs(aculele::AculeleEngineTestAccess::releaseSeconds(
                                          player.performer->engine(), 0) - 0.04f) < 1.0e-5f,
                      "formingChordMovesSounded did not move the sounded note and stop its string in 40 ms");
            else
                check(place68 == 1 && place76 == 307,
                      "formingChordMovesSounded off moved an already-sounded note");
            player.send({ { 0x80, 68, 64 }, { 0x80, 76, 64 } });
        }
    }

    if (failures != 0)
    {
        std::fprintf(stderr, "%d note change checks failed\n", failures);
        return EXIT_FAILURE;
    }
    std::puts("notes that end where the next begins play as a player's hand plays them");
    return EXIT_SUCCESS;
}
