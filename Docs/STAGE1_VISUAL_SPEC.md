# HELIOS: AFTERBURN — Stage 1 Visual & Material Asset Specification

> [!NOTE]
> These are **implementation specifications & shader node references** for Stage 1 `L_FlightLab`, not finished art assets. Keep Stage 1 in clean greybox geometry until every physics exit criterion passes.

---

## 1. `MPC_HeliosSuit` (Global Scalar Contract)
Create `Content/Helios/Materials/MPC_HeliosSuit` with these exact scalar names (pushed every frame by `UHeliosTelemetryBridgeComponent`):

| Scalar Name | Range | Meaning |
| :--- | :--- | :--- |
| `HeatRatio` | `0..1` | Global reactor/airframe thermal load (`>= 0.85` warning, `1.0` lockout) |
| `EnergyRatio` | `0..1` | Burst capacitor reserve |
| `MachNumber` | `0..1.5` | Air-relative Mach number |
| `NozzlePressureRatio` | `0.5..2.0` | Exit pressure / ambient pressure (`P_e / P_amb`) |
| `VaporConeActive` | `0` or `1` | Strict transonic condensation gate (`0.95 <= M <= 1.06`, `RH >= 0.55`, `T <= 298 K`) |
| `ShockDiamondsActive` | `0` or `1` | Strict Overdrive nozzle mismatch gate (`Overdrive && Throttle > 0.85 && |NPR - 1| > 0.18`) |
| `NozzleGlow_LHand`, `_RHand`, `_LFoot`, `_RFoot`, `_Dorsal` | `0..1` | Normalized per-emitter thermal collar glow above `120 °C` |

---

## 2. Five Independently Controlled Thrusters
| Emitter ID | Skeletal Mesh Socket | Niagara System | Per-Emitter User Parameters |
| :--- | :--- | :--- | :--- |
| `LHand` | `sock_thruster_lhand` | `NS_ThrusterPlume_Hand` | `Throttle`, `NozzleTempC`, `IsMisfiring` |
| `RHand` | `sock_thruster_rhand` | `NS_ThrusterPlume_Hand` | `Throttle`, `NozzleTempC`, `IsMisfiring` |
| `LFoot` | `sock_thruster_lfoot` | `NS_ThrusterPlume_Foot` | `Throttle`, `NozzleTempC`, `IsMisfiring` |
| `RFoot` | `sock_thruster_rfoot` | `NS_ThrusterPlume_Foot` | `Throttle`, `NozzleTempC`, `IsMisfiring` |
| `DorsalBooster` | `sock_thruster_dorsal` | `NS_ThrusterPlume_Dorsal` + `NS_ShockDiamonds` | `Throttle`, `NozzleTempC`, `NozzlePressureRatio`, `IsMisfiring` |

**Failure / Misfire Visual Rule:** When `IsMisfiring == true` (`Integrity < 0.60`), flicker plume scale `0.35–1.0`, shift core colour blue-white → erratic amber spark bursts, and emit micro smoke puffs.

---

## 3. Repulsor Exhaust & Heat Distortion (`M_HeatDistortion_Refract`)
* **Blend Mode:** Translucent; **Shading Model:** Unlit; **Output:** Refraction (Index of Refraction `1.0` → `1.045`).
* **Mesh:** Inverted tapered cone behind each active nozzle (`3.5 m` dorsal, `1.2 m` feet, `0.6 m` hands).
* **Wiring:**
  * Scroll two seamless Perlin/Voronoi normal maps along `-Y` at speed `lerp(1.5, 9.0, Throttle)`.
  * Gate opacity & refraction offset with Fresnel (`Exponent = 2.5`) × vertical fade × `clamp(NozzleTempC / 450, 0, 1)`.
  * Fade completely out when `Throttle < 0.05` — **zero distortion when idle**.
* **Reference HLSL snippet:** `Shaders/HeliosHeatDistortion.hlsl`.

---

## 4. Speed-Dependent FOV & Camera Effects
* **FOV Ramp (driven in `AHeliosSuitPawn::UpdateCameraPresentation`):**
  * `Precision`: `75°` (arm length `410 cm`, roll blend `0.15`)
  * `Cruise`: `92°` (arm length `490 cm`, roll blend `0.55`)
  * `Overdrive`: `112°` (arm length `560 cm`, roll blend `0.75`)
* **Post-Process Material (`PPM_SpeedOptics`) — restrained, zero permanent blur:**
  * Edge vignette intensity: `smoothstep(0.65, 1.15, MachNumber) * 0.28`
  * Subtle radial edge blur (outer 18% of screen only): `smoothstep(0.85, 1.25, MachNumber) * 0.015`
  * Micro chromatic aberration on transonic crossing (`0.97 <= Mach <= 1.03`): brief `0.25 s` pulse only.

---

## 5. Vapor Cone & Shock-Diamond Activation
* **Vapor Cone (`NS_VaporCone` / `M_VaporCone`):**
  * Attached to suit chest/waist (`sock_vapor_cone`), pointing along body `+X`.
  * Conical hollow mesh shell; opacity fades smoothly over `0.25–0.35 s` when `MPC_HeliosSuit.VaporConeActive` toggles `0 <-> 1`.
  * Density scales with `RelativeHumidity` (`0.55` barely wispy → `0.90` crisp opaque shell).
* **Shock Diamonds (`NS_ShockDiamonds` / `M_ShockDiamond`):**
  * Stacked additive translucent Mach-disk planes along dorsal nozzle `-X`.
  * Count: `5` disks; disk spacing = `lerp(0.32 m, 0.78 m, abs(NozzlePressureRatio - 1.0))`.
  * Strictly invisible outside `Overdrive` (`MPC_HeliosSuit.ShockDiamondsActive == 0`).

---

## 6. Basic Metallic Armour Material (`M_Armour_Master`)
* **Shading Model:** Default Lit (Metallic/Roughness — avoid Substrate in Stage 1).
* **Bare Alloy Panels:** Metallic `0.95`, Roughness `0.22–0.38` (never `0.0` mirror to keep Lumen Reflections denoiser stable during fast barrel rolls), subtle brushed normal anisotropy.
* **Painted Ceramic Trim:** Metallic `0.05`, Roughness `0.36–0.52`, restrained industrial slate/titanium/crimson accent palette (avoid neon blue/orange overload).
* **Thermal Emissive Collar:** Driven by per-emitter `NozzleGlow_*` (`0` = dark alloy → `0.5` dull cherry → `1.0` orange-white incandescent).
* **Environment Reflections:** Lumen Software RT baseline + Box/Sphere Reflection Captures inside Hangar/test bays for artifact-free metallic speculars.
