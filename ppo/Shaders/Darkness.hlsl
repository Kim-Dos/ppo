#include "LightingUtil.hlsl" 
#include "TeamVision.hlsl"

// PassCB에서 gInvViewProj만 필요
cbuffer cbPass : register(b2)
{
    float4x4 gView;
    float4x4 gInvView;
    float4x4 gProj;
    float4x4 gInvProj;
    float4x4 gViewProj;
    float4x4 gInvViewProj;
    // 나머지는 안 써도 됨
};

// 샘플러 (Common.hlsl 없이 직접 선언)
SamplerState gsamPointClamp : register(s1);

Texture2D gDepthTex : register(t0, space2);

struct VertexIn
{
    float2 Pos : POSITION;
};

struct VertexOut
{
    float4 PosH : SV_POSITION;
    float2 NDC : TEXCOORD0;
    float2 TexC : TEXCOORD1;
};

VertexOut VS(VertexIn vin)
{
    VertexOut v;
    v.PosH = float4(vin.Pos, 0.0f, 1.0f);
    v.NDC = vin.Pos;
    v.TexC.x = vin.Pos.x * 0.5f + 0.5f;
    v.TexC.y = -vin.Pos.y * 0.5f + 0.5f;
    return v;
}

float4 PS(VertexOut pin) : SV_TARGET
{
    float depth = gDepthTex.Sample(gsamPointClamp, pin.TexC).r;

    if (depth >= 1.0f)
        return gDarkColor;

    float4 posH = float4(pin.NDC.x, pin.NDC.y, depth, 1.0f);
    float4 posW = mul(posH, gInvViewProj);
    posW /= posW.w;
    float3 pixelPos = posW.xyz;

    float darkness = GetTeamDarkness(pixelPos.xz);

    float alpha = gDarkColor.a * darkness;
    return float4(gDarkColor.rgb, alpha);
}