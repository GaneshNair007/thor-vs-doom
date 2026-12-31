// HELIOS: AFTERBURN — Exhaust Heat Distortion Refraction Node (UE5 Custom HLSL)
// Material setup: Translucent, Unlit, Output to Refraction (1.0 .. 1.045)
// Inputs:
//   float2 UV
//   float  Time
//   float  Throttle      (0..1)
//   float  NozzleTempC   (25..900)
//   float3 WorldNormal
//   float3 CameraVector
//   Texture2D NoiseTex
//   SamplerState NoiseTexSampler

float TempFactor = saturate((NozzleTempC - 90.0) / 420.0);
float ActiveMask = saturate(Throttle * 1.4) * TempFactor;

float2 ScrollA = UV * float2(1.6, 2.8) + float2(0.0, -Time * lerp(1.5, 9.0, Throttle));
float2 ScrollB = UV * float2(2.7, 4.1) + float2(0.37, -Time * lerp(2.2, 12.0, Throttle));

float N1 = Texture2DSample(NoiseTex, NoiseTexSampler, ScrollA).r - 0.5;
float N2 = Texture2DSample(NoiseTex, NoiseTexSampler, ScrollB).r - 0.5;

// Fade cleanly at cone base/tip and grazing silhouette edge
float EdgeFade = pow(saturate(abs(dot(normalize(WorldNormal), normalize(CameraVector)))), 1.8);
float LengthFade = smoothstep(0.0, 0.15, UV.y) * smoothstep(1.0, 0.25, UV.y);

float Distortion = (N1 + N2) * 0.045 * ActiveMask * EdgeFade * LengthFade;
return 1.0 + Distortion;
