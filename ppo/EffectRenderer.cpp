#include "EffectRenderer.h"
#include "EffectDefinitions.h"
#include <algorithm>
#include <cmath>

using namespace DirectX;
using namespace VfxDefinitions;

namespace
{
	const EffectDefinition& GetEffect(EffectId effect)
	{
		return Effects[static_cast<std::size_t>(effect)];
	}
}

void EffectRenderer::Initialize(ID3D12Device* device, ID3D12GraphicsCommandList* uploadCommands,
	ID3D12RootSignature* rootSignature, DXGI_FORMAT colorFormat, DXGI_FORMAT depthFormat,
	DXGI_SAMPLE_DESC sampleDesc, UINT frameCount)
{
	constexpr UINT textureCount = static_cast<UINT>(std::size(Textures));
	mTextures.resize(textureCount);
	mBatches.resize(textureCount);
	mInstances.reserve(MaxInstances);

	D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
	heapDesc.NumDescriptors = textureCount;
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
	ThrowIfFailed(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(mHeap.GetAddressOf())));
	mSrvStep = device->GetDescriptorHandleIncrementSize(heapDesc.Type);

	for (UINT i = 0; i < textureCount; i++)
		LoadTexture(device, uploadCommands, i, Textures[i]);

	const auto vs = d3dUtil::CompileShader(L"Shaders/Effects.hlsl", nullptr, "VS", "vs_5_1");
	const auto ps = d3dUtil::CompileShader(L"Shaders/Effects.hlsl", nullptr, "PS", "ps_5_1");

	D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
	desc.pRootSignature = rootSignature;
	desc.VS = { vs->GetBufferPointer(), vs->GetBufferSize() };
	desc.PS = { ps->GetBufferPointer(), ps->GetBufferSize() };
	desc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
	desc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
	desc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
	auto& blend = desc.BlendState.RenderTarget[0];
	blend.BlendEnable = TRUE;
	blend.SrcBlend = D3D12_BLEND_ONE;
	blend.DestBlend = D3D12_BLEND_ONE;
	blend.BlendOp = D3D12_BLEND_OP_ADD;
	blend.SrcBlendAlpha = D3D12_BLEND_ZERO;
	blend.DestBlendAlpha = D3D12_BLEND_ONE;
	blend.BlendOpAlpha = D3D12_BLEND_OP_ADD;
	desc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
	desc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
	desc.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
	desc.SampleMask = UINT_MAX;
	desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	desc.NumRenderTargets = 1;
	desc.RTVFormats[0] = colorFormat;
	desc.DSVFormat = depthFormat;
	desc.SampleDesc = sampleDesc;
	ThrowIfFailed(device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(mPso.GetAddressOf())));

	for (UINT i = 0; i < frameCount; i++)
		mFrames.push_back(std::make_unique<UploadBuffer<Constants>>(device, textureCount, true));
}

void EffectRenderer::Update(float deltaTime)
{
	for (auto& instance : mInstances)
		instance.age += deltaTime;

	mInstances.erase(std::remove_if(mInstances.begin(), mInstances.end(), [](const Instance& instance) {
		return instance.age >= GetEffect(instance.effect).duration;
	}), mInstances.end());
}

void EffectRenderer::PlayAt(EffectId effect, const XMFLOAT3& position)
{
	if (static_cast<std::size_t>(effect) >= std::size(Effects) || mInstances.size() >= MaxInstances) return;

	Instance instance{ effect };
	instance.origin = position;
	instance.ready = true;
	mInstances.push_back(instance);
}

void EffectRenderer::PlayAttached(EffectId effect, EmitterId emitter)
{
	if (static_cast<std::size_t>(effect) >= std::size(Effects)) return;

	for (auto& instance : mInstances)
	{
		if (!instance.attached || instance.effect != effect || instance.emitter != emitter) continue;
		instance.age = 0.0f;
		instance.ready = false;
		return;
	}

	if (mInstances.size() >= MaxInstances) return;
	Instance instance{ effect };
	instance.attached = true;
	instance.emitter = emitter;
	mInstances.push_back(instance);
}

bool EffectRenderer::IsAttachedActive(EffectId effect, EmitterId emitter) const
{
	return std::any_of(mInstances.begin(), mInstances.end(), [effect, emitter](const Instance& instance) {
		return instance.attached && instance.effect == effect && instance.emitter == emitter;
	});
}

void EffectRenderer::UpdateAttachment(EffectId effect, EmitterId emitter, const XMFLOAT4X4& world)
{
	for (auto& instance : mInstances)
	{
		if (!instance.attached || instance.effect != effect || instance.emitter != emitter) continue;

		const auto& definition = GetEffect(effect);
		const XMMATRIX matrix = XMLoadFloat4x4(&world);
		const XMVECTOR forward = XMVector3TransformNormal(XMLoadFloat3(&definition.localForward), matrix);
		const XMVECTOR right = XMVector3TransformNormal(XMLoadFloat3(&definition.localRight), matrix);
		instance.ready = XMVectorGetX(XMVector3LengthSq(XMVector3Cross(right, forward))) > 1e-8f;
		if (!instance.ready) return;

		XMStoreFloat3(&instance.origin, XMVector3TransformCoord(XMLoadFloat3(&definition.attachmentOffset), matrix));
		XMStoreFloat3(&instance.forward, XMVector3Normalize(forward));
		XMStoreFloat3(&instance.right, XMVector3Normalize(right));
		return;
	}
}

void EffectRenderer::Draw(ID3D12GraphicsCommandList* commands, UINT frameIndex,
	const XMFLOAT4X4& transposedViewProj, const XMFLOAT3& cameraPosition,
	const XMFLOAT3& cameraRight, const XMFLOAT3& cameraUp,
	ID3D12DescriptorHeap* sceneHeap, D3D12_GPU_DESCRIPTOR_HANDLE skyDescriptor,
	const std::function<bool(EmitterId)>& isEmitterVisible)
{
	if (mInstances.empty() || frameIndex >= mFrames.size()) return;

	for (auto& batch : mBatches)
		batch.count = 0;

	bool hasSprites = false;
	for (const auto& instance : mInstances)
	{
		if (!instance.ready || (instance.attached && !isEmitterVisible(instance.emitter))) continue;

		const auto& definition = GetEffect(instance.effect);
		const XMVECTOR origin = XMLoadFloat3(&instance.origin);
		const XMVECTOR forward = XMLoadFloat3(&instance.forward);
		const XMVECTOR right = XMLoadFloat3(&instance.right);
		const XMVECTOR towardEye = XMLoadFloat3(&cameraPosition) - origin;
		const XMVECTOR view = XMVector3Normalize(towardEye);
		const float alignment = std::abs(XMVectorGetX(XMVector3Dot(view, forward)));
		float frontalWeight = (std::clamp)((alignment - 0.50f) / 0.42f, 0.0f, 1.0f);
		frontalWeight = frontalWeight * frontalWeight * (3.0f - 2.0f * frontalWeight);
		const float fade = 1.0f - instance.age / definition.duration;

		for (std::size_t i = 0; i < definition.layerCount; i++)
		{
			const auto& layer = definition.layers[i];
			if (layer.texture >= mBatches.size()) continue;
			auto& batch = mBatches[layer.texture];
			if (batch.count >= SpritesPerBatch) continue;

			XMVECTOR axisU = XMLoadFloat3(&cameraRight);
			XMVECTOR axisV = XMLoadFloat3(&cameraUp);
			float angleWeight = 1.0f;
			if (layer.facing == Facing::AxialSide)
			{
				const XMVECTOR across = XMVector3Cross(view, forward);
				if (XMVectorGetX(XMVector3LengthSq(across)) <= 1e-6f) continue;
				axisU = forward;
				axisV = XMVector3Normalize(across);
				angleWeight = 1.0f - frontalWeight;
			}
			else if (layer.facing == Facing::AxialFront)
			{
				axisU = right;
				axisV = XMVector3Normalize(XMVector3Cross(right, forward));
				angleWeight = frontalWeight;
			}
			if (angleWeight <= 0.001f) continue;

			if (layer.rotationDegrees != 0.0f)
			{
				float angle = XMConvertToRadians(layer.rotationDegrees);
				float cosAngle = std::cos(angle);
				float sinAngle = std::sin(angle);
				XMVECTOR originalAxisU = axisU;
				axisU = originalAxisU * cosAngle + axisV * sinAngle;
				axisV = axisV * cosAngle - originalAxisU * sinAngle;
			}

			const float strength = layer.intensity * fade * angleWeight;
			auto& sprite = batch.constants.sprites[batch.count++];
			float layerOffset = layer.offsetAlongU + layer.speedAlongU * instance.age;
			XMStoreFloat4(&sprite.origin, origin + forward * layer.forwardOffset + axisU * layerOffset);
			XMStoreFloat4(&sprite.axisU, axisU * layer.halfWidth);
			XMStoreFloat4(&sprite.axisV, axisV * layer.halfHeight);
			sprite.colorAndMaskMode = { layer.color.x * strength, layer.color.y * strength,
				layer.color.z * strength, layer.useRedAsMask ? 1.0f : 0.0f };
			hasSprites = true;
		}
	}

	if (!hasSprites) return;

	ID3D12DescriptorHeap* fxHeaps[] = { mHeap.Get() };
	commands->SetDescriptorHeaps(1, fxHeaps);
	commands->SetPipelineState(mPso.Get());
	commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	auto& upload = mFrames[frameIndex];
	const auto cbBase = upload->Resource()->GetGPUVirtualAddress();
	const UINT cbStride = d3dUtil::CalcConstantBufferByteSize(sizeof(Constants));
	for (UINT i = 0; i < static_cast<UINT>(mBatches.size()); i++)
	{
		auto& batch = mBatches[i];
		if (batch.count == 0) continue;
		batch.constants.viewProj = transposedViewProj;
		upload->CopyData(i, batch.constants);
		commands->SetGraphicsRootConstantBufferView(0, cbBase + static_cast<UINT64>(i) * cbStride);
		commands->SetGraphicsRootDescriptorTable(4, CD3DX12_GPU_DESCRIPTOR_HANDLE(
			mHeap->GetGPUDescriptorHandleForHeapStart(), static_cast<INT>(i), mSrvStep));
		commands->DrawInstanced(6, batch.count, 0, 0);
	}

	ID3D12DescriptorHeap* sceneHeaps[] = { sceneHeap };
	commands->SetDescriptorHeaps(1, sceneHeaps);
	commands->SetGraphicsRootDescriptorTable(4, skyDescriptor);
	commands->SetGraphicsRootDescriptorTable(5, sceneHeap->GetGPUDescriptorHandleForHeapStart());
}

void EffectRenderer::LoadTexture(ID3D12Device* device, ID3D12GraphicsCommandList* commands,
	UINT index, const wchar_t* path)
{
	auto& texture = mTextures[index];
	ThrowIfFailed(CreateDDSTextureFromFile12(device, commands, path, texture.resource, texture.upload));
	D3D12_SHADER_RESOURCE_VIEW_DESC srv = {};
	srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srv.Format = texture.resource->GetDesc().Format;
	srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srv.Texture2D.MipLevels = texture.resource->GetDesc().MipLevels;
	device->CreateShaderResourceView(texture.resource.Get(), &srv, CD3DX12_CPU_DESCRIPTOR_HANDLE(
		mHeap->GetCPUDescriptorHandleForHeapStart(), static_cast<INT>(index), mSrvStep));
}
