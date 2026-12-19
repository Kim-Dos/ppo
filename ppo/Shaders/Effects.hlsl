Texture2D<float4> gSpriteTexture : register(t0);
SamplerState gLinearClamp : register(s3);

struct Sprite
{
	float4 Origin;
	float4 AxisU;
	float4 AxisV;
	float4 ColorAndMaskMode;
};

cbuffer EffectCB : register(b0)
{
	float4x4 gViewProj;
	Sprite gSprites[64];
};

struct VertexOut
{
	float4 PosH : SV_Position;
	float2 TexC : TEXCOORD0;
	nointerpolation float4 ColorAndMaskMode : TEXCOORD1;
};

VertexOut VS(uint vertexID : SV_VertexID, uint instanceID : SV_InstanceID)
{
	static const float2 tex[6] = {
		float2(0, 1), float2(0, 0), float2(1, 0),
		float2(0, 1), float2(1, 0), float2(1, 1)
	};
	const Sprite sprite = gSprites[instanceID];
	const float2 uv = tex[vertexID];
	const float3 posW = sprite.Origin.xyz +
		(uv.x * 2.0f - 1.0f) * sprite.AxisU.xyz +
		(1.0f - uv.y * 2.0f) * sprite.AxisV.xyz;

	VertexOut result;
	result.PosH = mul(float4(posW, 1.0f), gViewProj);
	result.TexC = uv;
	result.ColorAndMaskMode = sprite.ColorAndMaskMode;
	return result;
}

float4 PS(VertexOut pin) : SV_Target
{
	const float4 sampled = gSpriteTexture.Sample(gLinearClamp, pin.TexC);
	const float3 sprite = lerp(sampled.rgb * sampled.a, sampled.rrr, pin.ColorAndMaskMode.w);
	return float4(sprite * pin.ColorAndMaskMode.rgb, 0.0f);
}
