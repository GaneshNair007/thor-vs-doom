// HELIOS: AFTERBURN — Supersonic Shock-Diamond (Mach Disk) Node (UE5 Custom HLSL)
// Material setup: Translucent Additive, Unlit
// Inputs:
//   float2 UV                  (U = radial 0..1, V = axial 0..1 down exhaust plume)
//   float  NozzlePressureRatio (P_e / P_amb)
//   float  ActiveGate          (MPC_HeliosSuit.ShockDiamondsActive: 0 or 1)

float PressureMismatch = saturate(abs(NozzlePressureRatio - 1.0) * 2.2);
float DiskFreq = lerp(6.0, 3.6, PressureMismatch); // Lower freq = wider spacing at high mismatch

// Axial repeating Mach diamond wave
float AxialWave = pow(saturate(cos((UV.y * DiskFreq - 0.25) * 6.2831853) * 0.5 + 0.5), 4.0);
float Radial = saturate(1.0 - abs(UV.x * 2.0 - 1.0) * (1.0 + UV.y * 0.65));
float Diamond = pow(Radial, 2.2) * AxialWave;
float PlumeFade = smoothstep(0.0, 0.08, UV.y) * smoothstep(1.0, 0.18, UV.y);

float Intensity = Diamond * PlumeFade * PressureMismatch * ActiveGate;
float3 CoreColor = lerp(float3(0.35, 0.65, 1.0), float3(1.0, 0.92, 0.78), saturate(Diamond * 1.4));
return CoreColor * Intensity * 6.5;
