# Build & Controls — HELIOS: STORMBREAK

## Build Status & Setup (UE 5.5)
Requires **Unreal Engine 5.5+**, **Visual Studio 2022** (*Game development with C++*), and optional **Blender 4.x** for generating `SK_Doom.fbx`, `SK_Thor.fbx`, and `SM_Mjolnir.fbx`:

```powershell
# 1. Generate FBX rigs once Blender is installed:
blender -b --factory-startup --python-exit-code 1 --python Tools/Blender/build_doom_rig.py
blender -b --factory-startup --python-exit-code 1 --python Tools/Blender/build_thor_rig.py

# 2. Generate Visual Studio solution & compile:
# Right-click HeliosAfterburn.uproject -> Generate Visual Studio project files
# Build HeliosAfterburnEditor | Development Editor | Win64

# 3. Run Automation Tests inside UE5 Session Frontend:
# Helios.FlightLab.*   (7 flight/atmosphere/thermal tests)
# Helios.Stormbreak.*  (5 combat/abilities/AI/squad/mission tests)
```

## Playable Localhost Games Running Right Now
| Game | URL | Controls |
| :--- | :--- | :--- |
| **Doom vs Thor: Interception (`Mnilax`)** | `http://127.0.0.1:4175/` | `WASD` Move · `Mouse` Aim · `G` Fly · `Space/X` Up/Down · `Shift` Boost · `LMB` Pulse · `RMB` Shield · `E` Redirect Lightning · `Q` Pull Debris · `T` Telekinesis · `H`/`1–4` Sentinels |
| **AEGIS · APEX (Titan + Thunderborn vs Juggernaut)** | `http://127.0.0.1:4173/` | `Free flight` → **`F6`** Boss Duel · **`F7`** Swap Titan/Thunderborn · **`F8`** Newton/Arcade · **`F9`** 3D Vectors · **`LMB`** Hammer Throw / Repulsor · **`1–4`** Storm Powers |
