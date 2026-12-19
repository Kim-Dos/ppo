#pragma once

#include "EffectRenderer.h"
#include <iterator>

namespace VfxDefinitions
{
	enum class Facing
	{
		Camera,
		AxialSide,
		AxialFront
	};

	struct SpriteLayer
	{
		UINT texture;
		Facing facing;
		float halfWidth;
		float halfHeight;
		float forwardOffset;
		DirectX::XMFLOAT3 color;
		float intensity;
		bool useRedAsMask;
		float rotationDegrees = 0.0f;
		float offsetAlongU = 0.0f;
		float speedAlongU = 0.0f;
	};

	struct EffectDefinition
	{
		float duration;
		DirectX::XMFLOAT3 attachmentOffset;
		DirectX::XMFLOAT3 localForward;
		DirectX::XMFLOAT3 localRight;
		const SpriteLayer* layers;
		std::size_t layerCount;
	};

	inline constexpr const wchar_t* Textures[] = {
		L"VFX/WarFx_Rifle2_Side.dds",
		L"VFX/WarFx_Rifle2_FrontRear.dds",
		L"VFX/WarFx_Impact_Glow.dds",
		L"VFX/WarFx_Impact_Spark.dds"
	};

	inline const SpriteLayer RifleMuzzleLayers[] = {
		{ 0, Facing::AxialSide, 27.0f, 23.0f, 23.0f, { 1.0f, 0.68f, 0.28f }, 1.8f, true },
		{ 1, Facing::AxialFront, 18.0f, 18.0f, 11.0f, { 1.0f, 0.68f, 0.28f }, 1.8f, true }
	};

	inline const SpriteLayer RifleImpactLayers[] = {
		{ 2, Facing::Camera, 32.0f, 32.0f, 0.0f, { 1.0f, 0.90f, 0.68f }, 1.2f, true },
		{ 3, Facing::Camera, 26.0f, 12.0f, 0.0f, { 1.0f, 0.58f, 0.18f }, 1.25f, true, 26.0f, 29.0f, 180.0f },
		{ 3, Facing::Camera, 23.0f, 10.0f, 0.0f, { 1.0f, 0.69f, 0.26f }, 1.05f, true, 147.0f, 28.0f, 155.0f },
		{ 3, Facing::Camera, 20.0f, 10.0f, 0.0f, { 1.0f, 0.46f, 0.12f }, 0.95f, true, 263.0f, 27.0f, 205.0f }
	};

	// Same order as EffectId. Attachment axes are in the parent mesh's local space.
	inline const EffectDefinition Effects[] = {
		{ 0.080f, { 0.0f, 61.0f, 9.2f }, { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, RifleMuzzleLayers, std::size(RifleMuzzleLayers) },
		{ 0.150f, {}, { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, RifleImpactLayers, std::size(RifleImpactLayers) }
	};

	static_assert(std::size(Effects) == static_cast<std::size_t>(EffectId::Count));
}
