# Quick Save

Install [Asset Composition](https://github.com/Neonalig/JC2-Asset-Composition) and deploy the ZIP through Vortex. Open **Mods** in the main or pause menu, choose Quick Save, pick the slot and accept changes. Settings apply at once, without a restart, and are saved per profile.

| Key | Action |
| --- | --- |
| F7 | Quick Save to the chosen slot (default: user save #10) |
| F8 | Quick Load from the same slot |

Rebind both under **Options > Controls > General**. F7 is the game's own unused Quick Save binding. Quick Save works wherever the pause menu allows saving. Missions and other no-save moments show Quick Save Unavailable. Quick Save overwrites the chosen slot without asking, so keep manual saves in other slots.

With [Spawn Helper](https://github.com/Neonalig/JC2-Spawn-Helper) set to anything but Claimed Outposts, free-roam saves, including quick saves, resume at the landing Spawn Helper picks rather than where you stood.

## Test

1. Enable Diagnostic Logging under Mods > Quick Save and restart.
2. Check `QuickSave.log` reports the version and "Watching Quick Save and Quick Load".
3. Open Options > Controls > General. Check Quick Save (F7) and Quick Load (F8) rows exist and can be rebound.
4. In free roam, press F7. Check the Quick Save toast and that the pause menu's Load Game list shows slot 10 updated.
5. Move somewhere else, press F8. Check the game loads back to the saved spot.
6. Start a mission and press F7. Check Quick Save Unavailable and no save is written.
7. Choose an empty slot in Mods > Quick Save, resume without restarting, press F8. Check No Quick Save.
8. With Diagnostic Logging on, change the slot in Mods and resume. Check one `Applied saved settings: Slot=...` line. Press F7 and check the new slot is written.
9. Turn Diagnostic Logging off and on again mid-session. Check the log appends rather than restarts.
10. Rebind Quick Save in Controls, restart and check the new key saves and F7 no longer does.
