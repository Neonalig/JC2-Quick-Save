#include "../src/Plugin.cpp"

int main()
{
    using namespace quicksave;
    if (SlotSetting(0) != 10 || SlotSetting(11) != 10 || SlotSetting(-1) != 10 || SlotSetting(1) != 1 || SlotSetting(10) != 10)
        return 3;
    if (!Chorded(true, false) || !Chorded(false, true) || Chorded(false, false))
        return 4;

    Trigger trigger;
    trigger.Reset();
    // A key held through the reset must be released before it fires.
    if (trigger.Pressed(true) || trigger.Pressed(true) || trigger.Pressed(false))
        return 5;
    if (!trigger.Pressed(true) || trigger.Pressed(true) || trigger.Pressed(false) || !trigger.Pressed(true))
        return 6;
    return 0;
}
