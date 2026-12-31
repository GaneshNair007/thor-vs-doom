# Reference Research — AEGIS, Doom vs Thor, and Cinderglass

All findings below are grounded in **actual cloned source code and documentation inspected locally** (`aegis` & `doom-vs-thor`) plus live breakdown research (`Cinderglass`).

## 1. Comparison Matrix

| System | AEGIS (`Mnilax/aegis`) | Doom vs Thor (`Mnilax/doom-vs-thor`) | Cinderglass (`Boxo`) | **HELIOS: STORMBREAK (Target)** |
| :--- | :--- | :--- | :--- | :--- |
| **Stack** | Three.js, WebGL2, Blender, Python, esbuild | Three.js `0.186.1`, Rapier 3D `0.19.3`, standalone HTML | Three.js browser game | **Unreal Engine 5.5 C++** + Blender Python pipeline |
| **Animation** | **26-channel** delta-varint baked curves (`motion32.py` → `motion32.js`), normalized phase gates, procedural recoil/venting, `Motion Lab` + `test/motion32.mjs` continuity bounds | Opening cinematic, combat poses, flight, hammer lightning barrages | Stylized flight, beam, shield, telekinesis gestures | **Native UE5 ABP + Control Rig + Montages + Hand IK + Layered Blend Per Bone + Cloth + `L_HeliosMotionLab`** |
| **Flight & Physics** | Velocity-lerp arcade flight, smoothstep tricks (`aero.js`), moving harbor deck transport, glancing portal rim collision | Rapier 3D physics, flying, boost (`Shift`), ascend/descend (`Space`/`X`) | Flight (`WASD`, `Space`/`C`, `Shift`, `V` dash), dive-kick (`Q`) | **Fixed-step `1/120 s` quaternion 6-DOF (`UHeliosFlightComponent`) + ISA atmosphere + character-specific movement adapters** |
| **Powers & Combat** | Repulsor pulse, twin beams, chest unibeam, salvo, tether, shield, slam, fracture; 27 modular suits | Pulse (`LMB`), shield (`RMB`), lightning redirect (`E`), pull debris (`Q`), telekinesis (`T`), shards (`B`), melee (`R`), 10 Sentinels (`H`, `1–4`) | Beam (`LMB`), magic bolts (`RMB`/`F`), shield (`G`), lift & throw cars/debris (`E`), dive-kick (`Q`), sky tear (`R`) | **Two full asymmetric characters:** Doom (8 tech-sorcery powers + 10 Doombots + telekinesis constraints) & Thor (8 storm/Mjolnir powers) |
| **Mission Structure** | Free flight, City patrol, Invasion rift, Gate run | **6-stage mission:** bridge fall → lightning barrage → 10 Sentinels → last cannon objective → final duel + **Thor's trial** + checkpoints | 3 sky anchors + gunships + city destruction | **6-stage *The Storm Over Vesper*** (Doom vs Thor AI) + **Alternate Thor Challenge** (vs Doom AI) |
| **Destruction** | Live building cell fracture + preserved `skinUVW` + collapse queue | Bridge ridges, lightning ground craters, debris | Destructible buildings & thrown vehicles | **Chaos Geometry Collections** (bridge sections, barriers, props) + dynamic scorch/impact decals |

## 2. What AEGIS Implements Best (Reused as Engineering Methodology)
- **Compact normalized-phase motion encoding** (`models/generators/motion32.py`): 26 channels per frame (spine pitch/yaw/roll/drop, R/L knee drive, R/L upper arm XYZ, elbow, wrist XYZ, glove closure, R/L collar reach & lift).
- **Independent entry/release gates** (`gates` in `src/motion32.js`): releasing a trigger mid-action smoothly blends back without pose teleportation.
- **Secondary action math** (`workCycle`): additive recoil, breath/venting, and body weight transfer layered on top of authored clips.
- **Automated animation continuity testing** (`test/motion32.mjs`): verifies arm travel `> 3` distinct values, airborne reticle dot product `> 0.995`, finite matrices across all 27 suits, and bounded one-frame hand travel at action start/release.
- **License note:** Preserved under AEGIS Attribution License 1.0 (crediting **AEGIS by Mnilax**); does NOT grant Marvel trademark rights.

## 3. What Doom vs Thor Implements Best
- Readability of **telegraphed lightning strikes** and raising terrain ridges / shields to redirect electricity (`E` / `RMB`).
- **6-stage escalating mission pacing** starting with a dramatic bridge fall & armor ignition recovery.
- **10-unit Sentinel command loop** (`1–4` orders) tied directly to the final cannon objective.
- **Thor's trial** alternate mode + saved checkpoints.

## 4. What Cinderglass Implements Best
- **Physical object weaponization:** grabbing trucks/cars/debris and throwing them into sky anchors (`E`).
- Fluid alternation between **beam (`LMB`)**, **magic bolts (`RMB`/`F`)**, **directional shield (`G`)**, and **dive-kick (`Q`)**.

## 5. Gaps in All Three References & How HELIOS: STORMBREAK Exceeds Them
- None of the three share **one unified, deterministic 6-DOF quaternion flight + ISA atmospheric subsystem** driving both movement and conditional VFX.
- None separate **true C++ simulation physics** from **multi-layered skeletal Animation Blueprints / Control Rig / Cloth**.
- **HELIOS: STORMBREAK** unifies **Doom (8 tech-sorcery powers + 10-Doombot squad)** and **Thor (8 Mjolnir/storm powers)** against **15-state intelligent AI controllers** across **6 storm-escalating mission stages**, while preserving the original **HELIOS/Iron Man** suit architecture as a third playable foundation.
