#pragma once

namespace quicksave
{
/// <summary>Reports a key press once when its held state rises.</summary>
class Trigger
{
    bool held{};
    bool armed{};

public:
    /// <summary>Returns true on the update where the key goes down.</summary>
    /// <remarks>A key already held when watching starts must be released before it fires.</remarks>
    bool Pressed(bool down)
    {
        const bool fired = down && !held && armed;
        held = down;
        armed = true;
        return fired;
    }

    void Reset()
    {
        held = true;
        armed = false;
    }
};

constexpr int kFirstUserSlot = 1;
constexpr int kLastUserSlot = 10;
constexpr int kDefaultSlot = 10;

/// <summary>Returns the user save slot to overwrite, falling back to the default for invalid values.</summary>
constexpr int SlotSetting(int value)
{
    return value >= kFirstUserSlot && value <= kLastUserSlot ? value : kDefaultSlot;
}

/// <summary>Returns true while Ctrl or Alt is held, leaving those chords to other shortcuts.</summary>
constexpr bool Chorded(bool control, bool alt)
{
    return control || alt;
}
}
