# HELIOS: STORMBREAK — Verification & Test Report

## 1. Localhost Playable Games (LIVE & VERIFIED)
- **`Mnilax/doom-vs-thor` (`http://127.0.0.1:4175/`):** Built cleanly via `node build.mjs` (`31` unique WebP textures, `12,472,659` bytes HTML). Verified live in browser (`0` console/page errors): Title screen (Doom in green hooded cloak, ring cannon, storm sky), Stage 03 `Face Thor` (both Doom & hovering Thor w/ Mjölnir, Sentinel, Drones, live armor `100 → 57` & strikes `0 → 1`).
- **`AEGIS · APEX` (`http://127.0.0.1:4173/`):** `test/apex.mjs` & `test/apex-duel.mjs` PASS; verified live in browser (`0` console/page errors): `CLOUD M1` (`VAPOR ON` + `SHOCK ON` at `M 1.02`, `VAPOR OFF` past transonic `M 1.14+`), `DRY M1` (`VAPOR OFF`, `SHOCK ON`), `BOSS DUEL [F6]` (`1800 → 1680 → 1470 HP`), `THUNDERBORN [F7]` (winged helm, crimson cape, Stormhammer, Sky Bolt, Bifrost).

## 2. UE 5.5 C++ Project Static Audit (`HeliosAfterburn`)
- Run after adding all `Stormbreak/` files, `Tests/HeliosStormbreakTests.cpp`, `Tools/Blender/*.py`, and `docs/*.md`.
- **UBT Compilation:** **NOT RUN** — Unreal Engine 5.5, Visual Studio 2022, and Blender are **not installed** on this machine. Do **not** claim UE5 compilation success until UBT passes.
- **Unfinished Items Requiring UE5/Blender Install:**
  - Binary `.uasset` generation (`SK_Doom`, `SK_Thor`, `SM_Mjolnir`, `ABP_Doom`, `ABP_Thor`, `CR_Doom`, `CR_Thor`, Niagara assets, Chaos Cloth paint weights, `L_HeliosMotionLab` map file).
  - Running `Helios.FlightLab.*` and `Helios.Stormbreak.*` inside Unreal Session Frontend & capturing in-engine UE5 gameplay screenshots.
