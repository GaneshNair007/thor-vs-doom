# HELIOS: AFTERBURN — Stage 1 Flight Laboratory (UE5.5)

C++ scaffold implementing the approved UE5 production specification for **HELIOS: AFTERBURN**:
- Deterministic 6-DOF **quaternion flight controller** running inside Chaos substepping (`FCalculateCustomPhysics`, `1/120 s`, SI units internally, `*100` / `*10000` at the `FBodyInstance` boundary).
- **5-emitter thruster array** (`LHand`, `RHand`, `LFoot`, `RFoot`, `DorsalBooster`) with independent integrity damage, asymmetric torque summation (`r × F`), deterministic misfire stutter below 60% integrity, and `Full` / `Sport` / `Manual` auto-trim assist.
- **ISA atmospheric model** (`UHeliosAeroAtmosphereSubsystem`) with altitude lapse rate, density, pressure, speed of sound, wind shear, and override zones (Dry Band vs. Humid Cloud Deck).
- **Thermal & capacitor economy** with convective airspeed/density cooling and 3.0 s Overdrive lockout hysteresis.
- **Condition-gated VFX/MPC bridge** (`UHeliosTelemetryBridgeComponent`) enforcing zero permanent VFX overload, plus a forward velocity-biased `UWorldPartitionStreamingSourceComponent` (`min(|v| * 2.8 s, 900 m)`).
- **Toggleable (`F3`) engineering HUD** (`AHeliosDebugTelemetryHUD`) with 3D emitter force arrows, CoM torque arrow, live readout, and 120-frame sparkline.

## Project Setup & Compile (UE 5.5+)

1. Install **Unreal Engine 5.5** (or 5.6; update `EngineAssociation` in `HeliosAfterburn.uproject`) and **Visual Studio 2022** with *Game development with C++*.
2. Right-click `HeliosAfterburn.uproject` → **Generate Visual Studio project files**.
3. Open `HeliosAfterburn.sln`, build `HeliosAfterburnEditor | Development Editor | Win64`.
4. Launch the Editor.

## Wiring Stage 1 Assets (`Content/Helios/`)

1. **Suit DataAsset (`DA_Suit_Mk1`)**: Content Browser → Miscellaneous → Data Asset → `HeliosSuitDataAsset`. Default constructor already populates all 5 emitters, mass (`210 kg`), PID gains, drag areas, and camera FOV/roll blends.
2. **Enhanced Input (`IMC_FlightDefault`)**: Create `InputAction` assets matching the `AHeliosSuitPawn` properties (`IA_MovePlanar` Axis2D, `IA_Look` Axis2D, `IA_Ascend` Axis1D, `IA_DescendBrake` Axis1D, `IA_ModeCruiseToggle` Bool, `IA_OverdriveHold` Bool, `IA_RollTrim` Axis1D, `IA_QuickDodge` Bool, `IA_CycleAssist` Bool) and bind them in `BP_HeliosSuit`.
3. **GameMode (`GM_FlightLab`)**: Set Default Pawn Class = `BP_HeliosSuit` and HUD Class = `HeliosDebugTelemetryHUD`.
4. **Material Parameter Collection (`MPC_HeliosSuit`)**: Add scalars: `HeatRatio`, `EnergyRatio`, `MachNumber`, `NozzlePressureRatio`, `VaporConeActive`, `ShockDiamondsActive`, `NozzleGlow_LHand`, `NozzleGlow_RHand`, `NozzleGlow_LFoot`, `NozzleGlow_RFoot`, `NozzleGlow_Dorsal`. Assign to `TelemetryBridge->SuitMPC`.
5. **Interior Mapping Shader**: Paste `Shaders/HeliosInteriorMap.hlsl` into a Custom node inside `M_InteriorMap_Window` when transitioning to Stage 2 skyscrapers.

## Stage 1 Flight Laboratory Exit Criteria (`L_FlightLab`)

- **Zone A (Launch Pad & Hover Grid):** Altitude poles (5–50 m), side-by-side Concrete and Water downwash basins.
- **Zone B (Urban Canyon Slalom):** Towers (60–220 m, gaps 14/22/35 m) to test glance-off deflection (`< 35°`) vs `CrashSlide` (`>= 35°`, `> 22 m/s`).
- **Zone C (Mach Corridor & Altitude Spire):** Register two `FHeliosAtmosphereZone` boxes via `UHeliosAeroAtmosphereSubsystem::RegisterAtmosphereZone` — a Dry Band (`HumidityOverride = 0.20`) and Humid Cloud Deck (`HumidityOverride = 0.85`). Verify `VaporConeActive` triggers **only** in the Humid band at `0.95 <= Mach <= 1.06`.
- **Zone D (Damage Test Pads):** Call `AHeliosSuitPawn::InjectEmitterDamage(LFoot, 0.6f)` and compare uncommanded roll torque in `Manual` vs compensated auto-trim in `Full`.
