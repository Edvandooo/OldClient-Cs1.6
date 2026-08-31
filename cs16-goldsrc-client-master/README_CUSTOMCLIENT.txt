CS 1.6 CUSTOM CLIENT - PERSONALIZATION V1
=========================================

BASE
----
FuryBaM/cs16-goldsrc-client, kept as a Steam GoldSrc Win32/x86 client.
No Xash-only API was added by the personalization layer.

WHAT IS IMPLEMENTED IN THIS V1
------------------------------
- In-client VGUI options menu: type `cc_menu` in console.
- Categories: HUD, Crosshair, Viewmodel, Radar, Scoreboard, Audio, Video,
  Controls, Advanced, Profiles/Presets.
- Buttons are connected to real client/engine CVARs; they are not mockups.
- Crosshair presets and live settings for size, gap, thickness, dot, T-shape,
  outline, dynamic behavior, color cycle and alpha cycle.
- Crosshair now uses `xhair_color` in the custom renderer and stays centered
  when HUD layout scale changes.
- Independent crosshair dot size, alpha and outline thickness CVARs.
- Viewmodel X/Y/Z offsets applied to the local weapon model only.
- Viewmodel sway intensity plus existing GoldSrc bob/weapon-lag controls.
- Radar controls wired to the base client's radar CVARs.
- Scoreboard avatar/health/money/packet-loss toggles.
- Audio/video/mouse controls that use normal legitimate GoldSrc CVARs.
- Client presets: classic, competitive, minimal, modern, low-end.
- Persistent named profiles saved under cstrike/customclient/profiles/*.cfg.
- Crosshair text export/import code (CCX1 format).
- Existing weapon prediction/events, Steam integration, spectator, buy/team
  menus and GoldSrc exports are left in place.

MAIN COMMANDS
-------------
cc_menu
cc_help
cc_hud
cc_crosshair
cc_viewmodel
cc_radar
cc_scoreboard
cc_audio
cc_video
cc_controls
cc_advanced
cc_profiles
cc_reset

cc_preset classic
cc_preset competitive
cc_preset minimal
cc_preset modern
cc_preset low

cc_crosshair_preset default
cc_crosshair_preset small
cc_crosshair_preset competitive
cc_crosshair_preset dot
cc_crosshair_preset sharp
cc_crosshair_export
cc_crosshair_import "CCX1:..."

cc_viewmodel_preset classic
cc_viewmodel_preset competitive
cc_viewmodel_preset low
cc_viewmodel_preset center
cc_viewmodel_preset minimal

cc_profile_save MyConfig
cc_profile_load MyConfig
cc_profile_delete MyConfig
cc_profile_export MyConfig
cc_profile_import MyConfig

CUSTOM CVARS
------------
cc_hud_scale                 0.65 .. 1.50
cc_hud_opacity               reserved for broader HUD migration
cc_viewmodel_x               -12 .. 12
cc_viewmodel_y               -12 .. 12
cc_viewmodel_z               -12 .. 12
cc_viewmodel_sway            0 .. 2
cc_crosshair_alpha           0 .. 1
cc_crosshair_dot_size        0 = follows thickness, otherwise custom size
cc_crosshair_outline         0/1
cc_crosshair_outline_thickness 1+

BUILD (WINDOWS / REQUIRED FOR THE DLL)
--------------------------------------
This repository's VGUI1 implementation derives from classes in Valve's
vgui.dll and therefore requires the MSVC x86 ABI. Build it with Visual Studio
C++ Win32/x86 tools; do not use an x64 target.

Fast path:
1. Double-click BUILD_CUSTOM_CLIENT.bat
2. The script builds Release/x86.
3. scripts/verify-client.ps1 verifies PE32/x86 and required GoldSrc exports.
4. Output is copied to CS16-CUSTOM-CLIENT\client.dll.

INSTALL
-------
1. Back up Half-Life\cstrike\cl_dlls\client.dll
2. Copy the new client.dll there.
3. Start Counter-Strike 1.6.
4. Open console and run: cc_menu

IMPORTANT LIMITATIONS OF THIS V1
--------------------------------
- A dedicated graphical crosshair preview box is not implemented yet; changes
  are immediate in-game and presets are live.
- `cc_hud_scale` is wired into the base client's existing HUD scale path, but
  the old GoldSrc HUD is not yet fully migrated to a transform-aware layout;
  not every legacy sprite/text element scales uniformly yet.
- Viewmodel FOV/true model transparency/animation-speed overrides are not
  forced because Steam GoldSrc does not expose a clean safe client API for all
  of them. X/Y/Z, bob and sway are implemented without touching gameplay.
- Scoreboard/radar styling builds on the modern/vanilla systems already in the
  base. Full freeform per-column/per-element dragging is not in this V1.

No cheat features were added: no ESP, wallhack, aimbot, triggerbot, automatic
bunnyhop, fake lag or server-state advantage.
