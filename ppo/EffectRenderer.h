#pragma once

#include "UploadBuffer.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

enum class EffectId
{
	RifleMuzzle,
	RifleImpact,
	Count
};

class EffectRenderer
{
public:
	using EmitterId = std::uint16_t;

	void Initialize(ID3D12Device* device, ID3D12GraphicsCommandList* uploadCommands,
		ID3D12RootSignature* rootSignature, DXGI_FORMAT colorFormat, DXGI_FORMAT depthFormat,
		DXGI_SAMPLE_DESC sampleDesc, UINT frameCount);

	void Update(float deltaTime);
	void PlayAt(EffectId effect, const DirectX::XMFLOAT3& position);
	void PlayAttached(EffectId effect, EmitterId emitter);
	bool IsAttachedActive(EffectId effect, EmitterId emitter) const;
	void UpdateAttachment(EffectId effect, EmitterId emitter, const DirectX::XMFLOAT4X4& world);

	void Draw(ID3D12GraphicsCommandList* commands, UINT frameIndex,
		const DirectX::XMFLOAT4X4& transposedViewProj, const DirectX::XMFLOAT3& cameraPosition,
		const DirectX::XMFLOAT3& cameraRight, const DirectX::XMFLOAT3& cameraUp,
		ID3D12DescriptorHeap* sceneHeap, D3D12_GPU_DESCRIPTOR_HANDLE skyDescriptor,
		const std::function<bool(EmitterId)>& isEmitterVisible);

private:
	static constexpr UINT SpritesPerBatch = 64;
	static constexpr UINT MaxInstances = 64;

	struct Instance
	{
		EffectId effect;
		EmitterId emitter = 0;
		bool attached = false;
		bool ready = false;
		float age = 0.0f;
		DirectX::XMFLOAT3 origin{};
		DirectX::XMFLOAT3 forward{ 0.0f, 1.0f, 0.0f };
		DirectX::XMFLOAT3 right{ 1.0f, 0.0f, 0.0f };
	};

	struct Sprite
	{
		DirectX::XMFLOAT4 origin{};
		DirectX::XMFLOAT4 axisU{};
		DirectX::XMFLOAT4 axisV{};
		DirectX::XMFLOAT4 colorAndMaskMode{};
	};

	struct Constants
	{
		DirectX::XMFLOAT4X4 viewProj{};
		Sprite sprites[SpritesPerBatch]{};
	};

	static_assert(sizeof(Constants) == 64 + SpritesPerBatch * 64);

	struct Batch
	{
		Constants constants{};
		UINT count = 0;
	};

	struct Texture
	{
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		Microsoft::WRL::ComPtr<ID3D12Resource> upload;
	};

	void LoadTexture(ID3D12Device* device, ID3D12GraphicsCommandList* commands,
		UINT index, const wchar_t* path);

	std::vector<Instance> mInstances;
	std::vector<Batch> mBatches;
	std::vector<Texture> mTextures;
	std::vector<std::unique_ptr<UploadBuffer<Constants>>> mFrames;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> mPso;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> mHeap;
	UINT mSrvStep = 0;
};
