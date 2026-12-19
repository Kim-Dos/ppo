#ifndef TEAM_VISION_HLSL_INTERFACE
#define TEAM_VISION_HLSL_INTERFACE

static const int MaxFogUnits = 64;

struct DarknessUnit
{
    float4 CenterPosRadius;
};

cbuffer cbDarkness : register(b1)
{
    float4 gDarkColor;
    float4 gGlowColor;
    DarknessUnit gUnits[MaxFogUnits];
    int gUnitCount;
    float3 gPad0;
    float2 gMapSize;
    float2 gPad1;
};

float GetTeamDarkness(float2 worldXZ)
{
    float darkness = 1.0f;

    [loop]
    for (int i = 0; i < gUnitCount; ++i)
    {
        float4 unit = gUnits[i].CenterPosRadius;
        float inner = unit.w * 0.8f;
        float outer = unit.w * 1.2f;
        float2 delta = worldXZ - unit.xz;
        float distanceSquared = dot(delta, delta);

        if (distanceSquared >= outer * outer)
            continue;
        if (distanceSquared <= inner * inner)
            return 0.0f;

        darkness = min(darkness, smoothstep(inner, outer, sqrt(distanceSquared)));
    }

    return darkness;
}

#endif
