#pragma once

#include "ProtocodusDSP/Oscillators/ContactGestures.h"

#include <array>
#include <cstddef>

namespace aculele
{
enum class HandGesture { StringBrush, FretShift, BodyTap, MuteStrings };

namespace detail
{
constexpr protocodus::dsp::oscillators::ContactGestureProfile makeHandGestureProfile(
    float seconds, float spacing, float colourHz, float force,
    float pickup, float air, float arm, float impact, int count) noexcept
{
    protocodus::dsp::oscillators::ContactGestureProfile profile {};
    profile.seconds = seconds;
    profile.colourHz = colourHz;
    profile.body = force;
    profile.pickup = pickup;
    profile.air = air;
    profile.arm = arm;
    profile.extraContacts = count - 1;
    profile.spreadSeconds = spacing;
    profile.impact = impact;
    profile.equalPulses = true;
    profile.durationBase = 1.15f;
    profile.durationVelScale = 0.25f;
    profile.colourBase = 0.65f;
    profile.colourVelScale = 0.50f;
    profile.levelJitter = 0.15f;
    profile.airJitter = 0.0f;
    profile.armJitter = 0.014f;
    profile.roundContactLength = false;
    return profile;
}
} // namespace detail

// Short contacts with the instrument. The force and moment drive its
// existing modal body and pickup observers. Friction also has a quiet
// direct path to the microphones, as it radiates at the contact itself.
class HandGestureSource
{
public:
    struct Drive
    {
        float force {}, moment {}, pickup {}, air {}, side {};
    };

    void clear() noexcept { gestures_.Clear(); }
    void restart() noexcept { gestures_.Restart(); }
    [[nodiscard]] bool active() const noexcept { return gestures_.Active(); }

    void stopChannels(int first, int last) noexcept
    {
        gestures_.StopChannels(first, last);
    }

    bool trigger(HandGesture gesture, float velocity, int channel, double rate) noexcept
    {
        const auto index = static_cast<std::size_t>(gesture);
        if (index >= profiles.size())
            return false;
        return gestures_.Trigger(profiles[index], velocity, channel, rate);
    }

    [[nodiscard]] Drive render() noexcept
    {
        const auto drive = gestures_.Render();
        return { drive.force, drive.moment, drive.pickup, drive.air, drive.airSide };
    }

private:
    // Authored envelopes and effective forces. The brush crosses four
    // strings, the plain-string shift uses a soft ~1 kHz friction band,
    // and the heel landing on four strings has softer contacts than a tap
    // to the top. Their levels are set below a Concert Strum at the same
    // velocity. None of these gestures pluck a pitched string.
    static constexpr std::array<protocodus::dsp::oscillators::ContactGestureProfile, 4> profiles {{
        detail::makeHandGestureProfile(0.009f, 0.004f, 1850.0f, 0.00140f, 0.00080f, 0.00095f,  0.031f, 0.12f, 4),
        detail::makeHandGestureProfile(0.075f, 0.000f, 1100.0f, 0.00016f, 0.00013f, 0.00028f, -0.046f, 0.00f, 1),
        detail::makeHandGestureProfile(0.005f, 0.000f, 1900.0f, 0.00200f, 0.00064f, 0.00029f,  0.024f, 0.82f, 1),
        detail::makeHandGestureProfile(0.011f, 0.002f,  720.0f, 0.00070f, 0.00050f, 0.00022f,  0.029f, 0.58f, 4)
    }};

    protocodus::dsp::oscillators::ContactGestures<8> gestures_ {};
};
} // namespace aculele
