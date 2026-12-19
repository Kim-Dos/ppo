#include "FrameResource.h"

FrameResource::FrameResource(ID3D12Device* device, UINT passCount, UINT objectCount, UINT skinnedObjectCount, UINT materialCount)
{
    ThrowIfFailed(device->CreateCommandAllocator(
        D3D12_COMMAND_LIST_TYPE_DIRECT,
        IID_PPV_ARGS(CmdListAlloc.GetAddressOf())));

    PassCB = std::make_unique<UploadBuffer<PassConstants>>(device, passCount, true);
    MaterialBuffer = std::make_unique<UploadBuffer<MaterialData>>(device, materialCount, false);
    ObjectCB = std::make_unique<UploadBuffer<ObjectConstants>>(device, objectCount, true);
    SkinnedCB = std::make_unique<UploadBuffer<SkinnedConstants>>(device, skinnedObjectCount, true);
    CursorCB = std::make_unique<UploadBuffer<CursorConstants>>(device, 1, true);
    SelectionCB = std::make_unique<UploadBuffer<SelectionConstants>>(device, 1, true);
    PickingCircleCB = std::make_unique<UploadBuffer<PickingCircleConstants>>(device, MaxPickingCircles, true);
    DarknessCB = std::make_unique<UploadBuffer<DarknessConstants>>(device, 1, true);
    HudQuads = std::make_unique<UploadBuffer<HudQuad>>(device, MaxHudQuads, false);
}

FrameResource::~FrameResource()
{

}