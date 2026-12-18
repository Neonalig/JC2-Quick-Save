#include "../src/Plugin.cpp"

int main()
{
    IMAGE_NT_HEADERS32 nt{};
    nt.Signature = IMAGE_NT_SIGNATURE;
    nt.FileHeader.Machine = IMAGE_FILE_MACHINE_I386;
    nt.FileHeader.TimeDateStamp = 0x4C1B5791;
    nt.OptionalHeader.SizeOfImage = 0x10D2000;
    if (!Supported(nt) || !Enabled(L".\\missing.ini"))
        return 1;
    ++nt.FileHeader.TimeDateStamp;
    if (Supported(nt))
        return 2;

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
