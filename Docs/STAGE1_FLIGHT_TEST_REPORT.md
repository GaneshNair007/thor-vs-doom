# HELIOS: AFTERBURN — Stage 1 Audit & Repeatable Flight Test Report

> [!IMPORTANT]
> **Compilation Status:** Unreal Engine 5.5 and a C++ compiler (`cl`/`g++`/`clang++`) are **not installed** on this machine, so **UnrealBuildTool (UBT) compilation has NOT passed yet**. Every static check below was performed on source, and every numeric flight measurement below was executed via a host Python mirror of the exact C++ SI equations (`dt = 1/120 s`). Once UE 5.5+ and VS 2022 are installed, run the included `Helios.FlightLab.*` Automation Tests to verify inside Chaos.

---

## 1. Code Correctness Audit Summary (Fixes Applied)

| # | Severity | File(s) | Root Cause Found | Fix Applied |
| :--- | :--- | :--- | :--- | :--- |
| 1 | **Critical** | `HeliosThrusterArrayComponent.cpp` | Foot offset (`Z = -0.95 m`) generated a large phantom pitch-down torque during pristine forward flight in `Manual` mode. | Baseline-subtracted torque model (`ActualTorque - NominalTorque`): healthy suit yields `0.0000 N·m`; damaged emitter yields proportional drift torque. |
| 2 | **Critical** | `HeliosThrusterArrayComponent.cpp` | In `Overdrive`, dorsal booster shared weight (`2.5 / 6.6 = 37.9%`), capping `Throttle` well below the `0.85` Shock Diamond gate. | Dorsal booster carries rated forward thrust first (up to `DorsalMaxN`); hands tuck cleanly; feet take residual + trim. |
| 3 | **Critical** | `HeliosSuitPawn.h/.cpp` | `AimRotation.Pitch` clamped to `[-89°, +89°]` caused Euler gimbal lock and prevented true 360° vertical loops. | Replaced with unit `FQuat AimQuat` updated incrementally via axis-angle yaw/pitch quaternions; `ComputeTargetAttitude` uses pure quaternion composition. |
| 4 | **Critical** | `HeliosFlightComponent.cpp` | `OnCustomPhysics` read `UObject`/`UWorld` pointers and mutated `LatestTelemetry`/`InputState` without synchronization. | Added `FCriticalSection` guards + immutable value snapshots (`FHeliosFlightParamsSnapshot`, `FHeliosAtmosphereModelSnapshot`, `FHeliosCollisionProbeResult`) so physics never touches `UObjects`. |
| 5 | **High** | `HeliosSuitDataAsset.h/.cpp` | Overdrive drew `116.6 u/s`, draining the `100 u` capacitor in `~1.05 s` and locking out thermally in `~1.2 s`; peak `48 kN` hit `M 1.85` in `4 s`. | Rebalanced to `26 kN` Overdrive (`CdA = 0.22`), `28 u/s` recharge, `0.0085` heat gain, `0.21` base cooling + `0.00020 * v`. |
| 6 | **High** | `HeliosFlightComponent.cpp` | In `Precision`, lateral strafe saturated thruster output and stole lift from vertical hover. | Vertical hover PID channel now computes first; planar strafe clamped to `14 kN` so lift retains priority. |
| 7 | **High** | `HeliosFlightComponent.cpp` | Wall scrapes fired `OnComponentHit` repeatedly and damaged emitters every frame. | Added `0.30 s` `ImpactDamageCooldownSec` inside `HandlePhysicsHit`. |
| 8 | **High** | `HeliosSuitPawn.cpp` | No input response if `IMC_FlightDefault`/`IA_*` assets weren't assigned in Editor; `OnComponentHit` never unbound. | Added direct keyboard/mouse fallback polling + `1–4` teleport presets + `R` repair + `T` damage test + `EndPlay` delegate cleanup. |
| 9 | **Medium** | `World/HeliosFlightLabBuilder.*`, `Core/HeliosFlightLabGameMode.*`, `DefaultEngine.ini` | Project had no playable greybox map builder or registered atmosphere test zones. | Added procedural greybox `AHeliosFlightLabBuilder` (Zones A–D, Dry Band & Humid Cloud Deck) + `AHeliosFlightLabGameMode` set as `GlobalDefaultGameMode`. |
| 10 | **Medium** | `UI/HeliosDebugTelemetryHUD.cpp` | Frame sparkline read dilated `GetDeltaSeconds()`, and panel was slightly narrow for key legend. | Switched to `FApp::GetDeltaTime() * 1000.0f` and widened readout panel to `640 × 245 px`. |

---

## 2. Measured Flight Physics Results (Host SI Math Mirror, `dt = 1/120 s`)

| Test ID | UE5 Automation Name | Measured Output (Host Mirror) | Target Gate | Status |
| :--- | :--- | :--- | :--- | :--- |
| **01** | `Helios.FlightLab.01_HoverStability30s` | Steady drift: `0.000000 m`; `0.5 m` disturbance overshoot: `0.0095 m`; settled: `20.000000 m` | `< 0.25 m` drift | **PASS (math)** / pending UBT |
| **02** | `Helios.FlightLab.02_VerticalAscentDescent` | 3 s climb: `111.57 m`; 6 s reversal/descent: `peak = 172.35 m`, `final = 37.60 m` (`vz = -64.94 m/s`) | Climb `> 80 m`, descend `> 40 m` below peak | **PASS (math)** / pending UBT |
| **03** | `Helios.FlightLab.03_ForwardAccelBraking` | `t_to_Mach1 = 3.66 s`; `v_term = 439.3 m/s (M 1.291)`; brake 3 s from `400 m/s → -28.2 m/s` | `> M 1.0`, strong retro brake | **PASS (math)** / pending UBT |
| **04** | `Helios.FlightLab.04_Quaternion360Loop` | 720-step combined pitch/roll loop: `max_norm_err = 2.22e-16` | `< 1e-6`, zero gimbal lock | **PASS (math)** / pending UBT |
| **05** | `Helios.FlightLab.05_DamagedThrusterTorque` | Pristine: `0.0000 N·m (4.24 u/s)`; `LFoot -60%` Manual: `97.08 N·m (3.62 u/s)`; Full Assist: `19.42 N·m (3.81 u/s)` | `~80%` trim compensation | **PASS (math)** / pending UBT |
| **06** | `Helios.FlightLab.06_AtmoVaporConeGating` | Dry Band (`RH=0.20, T=301.5 K`): Gate `OFF`; Humid Cloud Deck (`RH=0.85, T=278.0 K`): Gate `ON` | Strictly gated | **PASS (math)** / pending UBT |
| **07** | `Helios.FlightLab.07_ThermalOverloadRecovery` | Hover eq `17.0%` (`100%` cap); Cruise eq `49.5%` (`100%` cap); Overdrive warn `3.76 s`, lockout `5.11 s` (`23.9%` cap left); Cruise recovery `3.38 s` (`72.0%`), Hover recovery `3.01 s` (`61.1%`) | Lockout under OD, `>= 3.0 s` recovery | **PASS (math)** / pending UBT |

---

## 3. Running Inside Unreal Engine 5.5+
1. Right-click `HeliosAfterburn.uproject` → **Generate Visual Studio project files**.
2. Build `HeliosAfterburnEditor | Development Editor | Win64`.
3. Fix any engine-version-specific warnings reported by UBT, then run **Tools → Session Frontend → Automation → `Helios.FlightLab`**.
4. Open default map and hit **Play** — `AHeliosFlightLabGameMode` spawns the greybox testbed automatically (`WASD`/Mouse, `Space`/`Ctrl`, `Shift` Cruise toggle, `F` Overdrive hold, `Q`/`E` roll, `Alt` dodge, `Tab` assist cycle, `T` inject `LFoot` `-60%` damage, `R` repair, `1–4` teleport presets, `F3` 3D vector telemetry).
