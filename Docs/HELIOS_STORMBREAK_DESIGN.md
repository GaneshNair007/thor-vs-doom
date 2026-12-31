# HELIOS: STORMBREAK — Design Summary

**Mission:** *The Storm Over Vesper* (6-stage aerial/ground confrontation)  
**Default Campaign:** Play as **Doctor Doom** (`8` tech-sorcery powers + `10` Doombot Sentinels + Telekinesis) vs AI-controlled **Thor** (`15`-state boss AI).  
**Alternate Challenge:** **Thor's Trial** — Play as **Thor** (`8` storm/Mjolnir powers) vs AI-controlled **Doctor Doom**.  
**Preserved Foundation:** Original `HELIOS` / Iron Armour 6-DOF quaternion flight controller (`UHeliosFlightComponent`) & ISA atmosphere (`UHeliosAeroAtmosphereSubsystem`).

## Stage Progression
1. **Stage 1 — The Fall:** Bridge strike opening; recover into levitation flight.
2. **Stage 2 — Storm Warning:** Dodge/block telegraphed sky lightning barrages with `ForceBarrier`.
3. **Stage 3 — Sentinel Protocol:** Deploy & command up to `10` pooled Doombots (`Defend`/`Attack`/`Suppress`/`Retrieve`/`Assemble`).
4. **Stage 4 — The Last Cannon:** Contest the central bridge cannon while Thor intercepts.
5. **Stage 5 — God of Thunder:** Overloaded storm phase combining hammer throws, chain lightning, and shockwaves.
6. **Stage 6 — Final Confrontation:** Defeat Thor / Doom → Victory or Defeat → Replay.

## Live Browser Counterparts Verified Locally
- **Mnilax's `doom-vs-thor` (Interception):** `http://127.0.0.1:4175/` (`0` console errors, verified live).
- **`AEGIS · APEX` (Iron/Titan + Thunderborn vs Juggernaut Boss + SO(3) physics):** `http://127.0.0.1:4173/` (`0` console errors, verified live).
