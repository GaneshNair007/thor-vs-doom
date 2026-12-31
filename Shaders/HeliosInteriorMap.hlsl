// HELIOS: AFTERBURN — Analytical Interior Mapping (UE5 Custom Material Node)
// Inputs:
//   float2 UV              - Facade UV tiled per window bay (1 tile = 1 room)
//   float3 TangentViewDir  - TransformVector(WorldViewDir, World->Tangent) normalized
//   float  RoomDepthScale  - e.g. 0.85 (range 0.55 - 1.35 per room)
//   float  NightFactor     - MPC_TimeOfDay.NightFactor (0 = noon, 1 = midnight)
//   Texture2D RoomAtlas    - 2x2 packed atlas: Office / ResLit / ResDim / Lobby
//   SamplerState RoomAtlasSampler
// Output:
//   float4 (RGB = interior colour, A = lit emissive mask)

float2 TileId  = floor(UV);
float2 LocalUV = frac(UV) * 2.0 - 1.0;

// Deterministic per-room hash
float H1 = frac(sin(dot(TileId, float2(127.1, 311.7))) * 43758.5453);
float H2 = frac(sin(dot(TileId, float2(269.5, 183.3))) * 43758.5453);

float Depth = lerp(0.55, 1.35, H1) * RoomDepthScale;

// Ray inside normalized [-1, 1] x [-1, 1] x [-Depth, 0] room volume
float3 RayDir = normalize(float3(TangentViewDir.x, TangentViewDir.y, -max(abs(TangentViewDir.z), 0.001)));
float3 RayOrigin = float3(LocalUV, 0.0);

// Slab intersection against back, side, ceiling and floor planes
float3 TargetPlane = float3(sign(RayDir.xy), -Depth);
float3 T = (TargetPlane - RayOrigin) / RayDir;
float THit = min(min(T.x, T.y), T.z);
float3 HitPos = RayOrigin + RayDir * THit;

// Pick face UV cleanly without stretching
float2 FaceUV;
if (THit == T.z)
{
    FaceUV = HitPos.xy * 0.5 + 0.5;
}
else if (THit == T.x)
{
    FaceUV = float2(HitPos.z / -Depth, HitPos.y * 0.5 + 0.5);
}
else
{
    FaceUV = float2(HitPos.x * 0.5 + 0.5, HitPos.z / -Depth);
}

// Select quadrant inside 2x2 atlas
float2 Cell = float2(step(0.5, H1), step(0.5, H2));
float2 AtlasUV = (saturate(FaceUV) + Cell) * 0.5;
float3 RoomColor = Texture2DSample(RoomAtlas, RoomAtlasSampler, AtlasUV).rgb;

// Corner ambient occlusion inside room box
float CornerAO = saturate(1.0 - 0.38 * (abs(HitPos.x) * abs(HitPos.y)));
RoomColor *= CornerAO;

// Probability of lit room increases with NightFactor
float IsLit = step(frac(H2 * 13.7), lerp(0.18, 0.72, NightFactor));
return float4(RoomColor * lerp(0.12, 1.15, IsLit), IsLit);
