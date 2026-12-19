#include <Windows.h>
#include "JC2Controls.h"
#include "JC2Gameplay.h"
#include "JC2Handlers.h"
#include "JC2Logging.h"
#include "JC2Settings.h"
#include "JC2Startup.h"
#include "QuickSave.h"
#include <cstdio>
#include <cstring>
#include <filesystem>

namespace
{
constexpr DWORD kSaveGame = 0x24B020;      // CLuaGame::SaveGame(slot); ignores this.
constexpr DWORD kLoadGame = 0x311DE0;      // CGame::LoadGame(slot) -> bool.
constexpr DWORD kSaveAvailable = 0x254840; // CLuaGame::LoadSaveAvailable(bool*).
constexpr DWORD kGame = 0xD8FC34;
constexpr DWORD kPlayerManager = 0xD8FB24;
constexpr DWORD kSlots = 0x3F0, kSlotSize = 0x38, kSlotUsed = 0x2C;
constexpr DWORD kCooldownMs = 1500;

BYTE* image;
jc2::logging::Live logFile;
jc2::LiveSettings liveSettings{"jc2.quick-save"};
wchar_t iniPath[MAX_PATH]{};
int slot = quicksave::kDefaultSlot;
const jc2::ControlsV1* controls;
jc2::Control saveKey{}, loadKey{};
quicksave::Trigger savePress, loadPress;
ULONGLONG lastAction{};

template<typename T> T Read(const BYTE* object, DWORD offset)
{
    T value;
    std::memcpy(&value, object + offset, sizeof(value));
    return value;
}

void Log(const char* message)
{
    logFile.Write(message);
}

bool Supported(const IMAGE_NT_HEADERS32& nt)
{
    return nt.Signature == IMAGE_NT_SIGNATURE && nt.FileHeader.Machine == IMAGE_FILE_MACHINE_I386 &&
        nt.FileHeader.TimeDateStamp == 0x4C1B5791 && nt.OptionalHeader.SizeOfImage == 0x10D2000;
}

bool StockCode()
{
    return !std::memcmp(image + kSaveGame, "\x55\x8B\xEC\x8B\x45\x08\x8B\x0D\x34\xFC\x18\x01", 12) &&
        !std::memcmp(image + kLoadGame, "\x55\x8B\xEC\x8B\x45\x08\x56\x50\x8B\xF1", 10) &&
        !std::memcmp(image + kSaveAvailable, "\x55\x8B\xEC\xA1\x34\xFC\x18\x01\x80\x78\x65\x00", 12);
}

BYTE* Game()
{
    return Read<BYTE*>(image, kGame);
}

// The save manager is idle when no request is queued and no load is pending.
bool Idle(const BYTE* game)
{
    return game && !Read<DWORD>(game, 4) && !Read<BYTE>(game, 0x3E7);
}

bool SaveAvailable()
{
    bool available{};
    using Query = void(__thiscall*)(void*, bool*);
    reinterpret_cast<Query>(image + kSaveAvailable)(nullptr, &available);
    return available;
}

bool SlotUsed(const BYTE* game, int index)
{
    return Read<BYTE>(game, kSlots + index * kSlotSize + kSlotUsed) != 0;
}

bool Focused()
{
    DWORD process{};
    return GetWindowThreadProcessId(GetForegroundWindow(), &process) && process == GetCurrentProcessId();
}

void* Input()
{
    const auto* manager = Read<const BYTE*>(image, kPlayerManager);
    const auto* player = manager ? Read<const BYTE*>(manager, 0x3570) : nullptr;
    const auto* bindings = player ? Read<const BYTE*>(player, 0x188) : nullptr;
    return bindings ? Read<void*>(bindings, 4) : nullptr;
}

void LogAction(const char* action, const char* result)
{
    if (!logFile.Enabled())
        return;
    char line[160];
    sprintf_s(line, "%s slot %d: %s", action, slot, result);
    Log(line);
}

void QuickSave(BYTE* game)
{
    if (!Idle(game) || !SaveAvailable())
    {
        jc2::ShowToast("Quick Save Unavailable", jc2::HudStatusIcon::Failure);
        LogAction("Quick Save", Idle(game) ? "the game does not allow saving here." : "the save manager is busy.");
        return;
    }
    using Save = void(__thiscall*)(void*, int);
    reinterpret_cast<Save>(image + kSaveGame)(nullptr, slot);
    jc2::ShowToast("Quick Save", jc2::HudStatusIcon::Success);
    LogAction("Quick Save", "requested.");
}

void QuickLoad(BYTE* game)
{
    if (!Idle(game))
    {
        jc2::ShowToast("Quick Load Unavailable", jc2::HudStatusIcon::Failure);
        LogAction("Quick Load", "the save manager is busy.");
        return;
    }
    if (!SlotUsed(game, slot))
    {
        jc2::ShowToast("No Quick Save", jc2::HudStatusIcon::Failure);
        LogAction("Quick Load", "the slot is empty.");
        return;
    }
    using Load = bool(__thiscall*)(BYTE*, int);
    const bool started = reinterpret_cast<Load>(image + kLoadGame)(game, slot);
    if (started)
        jc2::ShowToast("Quick Load", jc2::HudStatusIcon::Pending);
    else
        jc2::ShowToast("Quick Load Failed", jc2::HudStatusIcon::Failure);
    LogAction("Quick Load", started ? "started." : "the game declined the load.");
}

// Re-reads Slot and Logging after a Mods menu save. Both only matter when a key fires, so they apply at once.
void ApplySettings()
{
    if (!liveSettings.Changed())
        return;
    const int nextSlot = quicksave::SlotSetting(GetPrivateProfileIntW(L"General", L"Slot", quicksave::kDefaultSlot, iniPath));
    const bool logging = jc2::logging::Enabled(iniPath, L"General");
    if (nextSlot == slot && logging == logFile.Enabled())
        return;
    char line[160];
    sprintf_s(line, "Applied saved settings: Slot=%d, Logging=%d.", nextSlot, logging ? 1 : 0);
    if (logging)
        logFile.Enable(true);
    Log(line);
    logFile.Enable(logging);
    slot = nextSlot;
}

bool __cdecl Poll(const MSG* message)
{
    if (message)
        return true;
    const jc2::HandlerScope handler("QuickSave::Poll");
    ApplySettings();
    void* input = Input();
    if (!input || !Focused() || !jc2::ReadGameplayState(image).Interactive())
    {
        savePress.Reset();
        loadPress.Reset();
        return true;
    }
    const bool chorded = quicksave::Chorded(GetAsyncKeyState(VK_CONTROL) < 0, GetAsyncKeyState(VK_MENU) < 0);
    const bool save = savePress.Pressed(!chorded && controls->held(input, saveKey));
    const bool load = loadPress.Pressed(!chorded && controls->held(input, loadKey));
    if (!save && !load)
        return true;
    const auto now = GetTickCount64();
    if (now - lastAction < kCooldownMs)
        return true;
    lastAction = now;
    auto* game = Game();
    if (!game)
        return true;
    if (load)
        QuickLoad(game);
    else
        QuickSave(game);
    return true;
}

bool Start()
{
    controls = jc2::GetControls();
    if (!controls)
    {
        Log("The Controls API is unavailable. Check Asset Composition 0.9.8 or later.");
        return false;
    }
    saveKey = {controls->actionId("QUICK_SAVE"), controls->keyId("F7"), VK_F7};
    loadKey = {controls->actionId("QUICK_LOAD"), controls->keyId("F8"), VK_F8};
    if (saveKey.action == jc2::unbound || loadKey.action == jc2::unbound)
    {
        Log("The game did not register the QUICK_SAVE and QUICK_LOAD actions.");
        return false;
    }
    savePress.Reset();
    loadPress.Reset();
    const bool watching = jc2::WatchWindow("QuickSave::Poll", Poll, 20);
    char line[160];
    sprintf_s(line, "Watching Quick Save and Quick Load (actions %u and %u) for slot %d.",
        saveKey.action, loadKey.action, slot);
    Log(watching ? line : "Could not register the key watcher.");
    return watching;
}
}

extern "C" __declspec(dllexport) void __cdecl InitializeASI()
{
    static LONG initialized{};
    if (InterlockedExchange(&initialized, 1))
        return;
    wchar_t exe[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, exe, MAX_PATH);
    if (!length || length >= MAX_PATH)
        return;
    const auto root = std::filesystem::path(exe).parent_path();
    const auto ini = jc2::SettingsFile(root, "jc2.quick-save");
    image = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    const bool supported = dos && dos->e_magic == IMAGE_DOS_SIGNATURE &&
        Supported(*reinterpret_cast<const IMAGE_NT_HEADERS32*>(image + dos->e_lfanew)) && StockCode();
    wcscpy_s(iniPath, ini.c_str());
    slot = quicksave::SlotSetting(GetPrivateProfileIntW(L"General", L"Slot", quicksave::kDefaultSlot, iniPath));
    const auto log = root / L"JC2QuickSave.log";
    logFile.Begin(log.c_str(), jc2::logging::Enabled(iniPath, L"General"));
    Log(supported ? "Quick Save " MOD_VERSION " loaded." : "Quick Save " MOD_VERSION " unsupported executable.");
    if (!supported)
        return;
    if (!jc2::ScheduleStartup("QuickSave::Install", Start))
        Log("Could not schedule startup. Check Asset Composition 0.9.8 or later.");
}
