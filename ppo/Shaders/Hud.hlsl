#include "TeamVision.hlsl"

struct HudQuad
{
    float4 RectNdc;
    float4 TintAndTexture;
};

StructuredBuffer<HudQuad> gHudQuads : register(t0, space1);
Texture2D gMapTexture : register(t0);
SamplerState gLinearClamp : register(s3);

struct VertexOut
{
    float4 PosH : SV_POSITION;
    float2 TexC : TEXCOORD0;
    nointerpolation float4 TintAndTexture : COLOR;
};

VertexOut VS(uint vertexID : SV_VertexID, uint instanceID : SV_InstanceID)
{
    static const float2 corners[6] =
    {
        float2(0, 0), float2(1, 0), float2(1, 1),
        float2(0, 0), float2(1, 1), float2(0, 1)
    };

    HudQuad quad = gHudQuads[instanceID];
    float2 uv = corners[vertexID];

    VertexOut vout;
    vout.PosH = float4(lerp(quad.RectNdc.xy, quad.RectNdc.zw, uv), 0.0f, 1.0f);
    vout.TexC = uv;
    vout.TintAndTexture = quad.TintAndTexture;
    return vout;
}

float4 PS(VertexOut pin) : SV_Target
{
    float mode = pin.TintAndTexture.w;
    if (mode < 0.5f)
        return float4(pin.TintAndTexture.rgb, 1.0f);

    float3 mapColor = gMapTexture.Sample(gLinearClamp, pin.TexC).rgb;
    float gray = dot(mapColor, float3(0.2126f, 0.7152f, 0.0722f));
    float3 color = lerp(gray.xxx, mapColor, 0.25f) * pin.TintAndTexture.rgb;

    if (mode > 1.5f)
    {
        float2 worldXZ = float2(pin.TexC.x - 0.5f, 0.5f - pin.TexC.y) * gMapSize;
        float darkness = GetTeamDarkness(worldXZ);
        color *= lerp(1.0f, 0.40f, darkness);
    }

    return float4(color, 1.0f);
}