# AEGIS → HELIOS: STORMBREAK (UE5.5) Technical Mapping

How every engineering technique inspected in `Mnilax/aegis` translates into native **Unreal Engine 5.5** systems (never raw JS-to-C++ ports).

| AEGIS Source Technique | Files Inspected | UE 5.5 Native Equivalent in `HeliosAfterburn` |
| :--- | :--- | :--- |
| **26-channel motion curves** (spine, drop, knees, arms, elbows, wrists, fingers, collars) | `models/generators/motion32.py`, `src/motion32.js` | `UAnimSequence` / `UAnimMontage` authored on `SKEL_Doom` & `SKEL_Thor` + `FHeliosMotionLayerSnapshot` driven by `UHeliosCharacterAnimationComponent` |
| **Action phase gates** (`gates[name] = [enter, release]`) | `src/motion32.js` | Montage Blend-In / Blend-Out profiles + `UAnimNotifyState` windows (`Windup`, `Active`, `Release`, `FollowThrough`, `Recovery`) |
| **Procedural `workCycle` recoil & venting** | `src/motion32.js` | Additive `LocalSpace` recoil curves + **Layered Blend Per Bone** (`spine_02` upper-body combat over lower-body locomotion/flight) |
| **Airborne wrist reticle constraint** (`aimMin > 0.995`) | `src/motion32.js`, `test/motion32.mjs` | **Control Rig (`CR_Doom`, `CR_Thor`)** FABRIK / Two-Bone Hand IK + Aim Offset aligned to `UHeliosTargetingComponent` |
| **Secondary armor & cape dynamics** | `src/suits.js`, `src/hero.js` | **Chaos Cloth** (preferred on cloak/cape meshes) with bone-chain spring-damper fallback in `UHeliosCharacterAnimationComponent` |
| **Modular Blender → Python → Runtime pipeline** | `models/README.md`, `models/generators/motion32.py` | `Tools/Blender/build_doom_rig.py`, `Tools/Blender/build_thor_rig.py`, `Tools/Blender/export_motion_curves.py` → FBX (`SK_Doom`, `SK_Thor`, `SM_Mjolnir`) |
| **Motion Lab animation inspector** | `src/lab.js`, `src/lab.html` | **`L_HeliosMotionLab`** + `UHeliosCharacterAnimationComponent` preview stepping (`bPreviewMode`, `PreviewPhase`, `PreviewActionName`) |
| **Animation continuity tests** (`arm.size > 3`, hand travel bounds) | `test/motion32.mjs` | **`Source/HeliosAfterburn/Tests/HeliosStormbreakTests.cpp`** checking phase monotonicity, finite transforms, bounded per-frame travel, and clean enter/release blends |
| **Single-file embedded asset data** | `scripts/embed19.mjs` | UE5 `UPrimaryDataAsset` (`DA_DoomAbilities`, `DA_ThorAbilities`) + `Content/Characters/Doom|Thor/` folder convention |
| **Substepped physics (`dt <= 1/60`)** | `src/main.js` | Existing `FCalculateCustomPhysics` (`1/120 s` Chaos substepping) inside `UHeliosFlightComponent` |
