#pragma once

#include "d3dApp.h"
#include "MathHelper.h"
#include "UploadBuffer.h"
#include "FrameResource.h"
#include "GeometryGenerator.h"
#include "Terrain.h"
#include "Camera.h"
#include "GameObject.h"
#include "SkinnedMesh.h"
#include "Player.h"
#include "PhysicsHelper.h"
#include "Pathfinder.h"
#include "EffectRenderer.h"

#include "Button.h"

using Microsoft::WRL::ComPtr;
using namespace DirectX;
using namespace DirectX::PackedVector;

extern const int gNumFrameResources;

enum class RenderLayer : int
{
	Opaque = 0,
	SkinnedOpaque,
	Debug,
	Sky,
	UI,
	Count
};

enum class GameObjectLayer : int
{
	Sky = 0,
	Environment,
	Object,
	Picking,
	Count
};

struct SpecialKeyInput
{
	bool isShift = false;
	bool isCtrl = false;

};

struct UIKeyInput
{
	//bool isA = false; // attack
	//bool isP = false; // patrol
	//bool isH = false; // hold

	bool isB = false; // Build -> commandCenter or Tower

	bool isU = false; // Upgrade

	bool isO = false; // Objects -> Hunter Knight Slave -> Summon

	bool isK = false; //Knight
	bool isN = false; //Hunter
	bool isL = false; //Slave
	bool isC = false; // commandCenter
	bool isT = false; //Tower
};

struct SpawnInfo
{
	XMFLOAT3 playerPos;
	XMFLOAT3 cameraPos;
	XMFLOAT3 cameraLook;
};

enum class BoundingShape
{
	Box,
	Cylinder
};

struct PendingBoundingBuild
{
	GameObject* object = nullptr;
	BoundingShape shape = BoundingShape::Box;
	int segments = 16;
};

struct PendingDeadObject {
	GameObject* object = nullptr;
	float remaintime = 5.0f;
};

class DummyApp : public D3DApp
{
public:

	DummyApp(HINSTANCE hInstance, NetworkBridge* bridge);
	DummyApp(const DummyApp& rhs) = delete;
	DummyApp& operator=(const DummyApp& rhs) = delete;
	~DummyApp();

	void SummonKnight();
	void SummonHunter();
	void SummonSlave();
	void SummonCommandCenter();

	

	virtual bool Initialize()override;

private:

	virtual void OnResize()override;
	virtual void Update(const GameTimer& gt)override;
	virtual void Draw(const GameTimer& gt)override;

	void DrawCursor();
	void DrawSelectionRect();
	void DrawPickingCircles();
	void DrawDarkness();
	void DrawHud();
	void DrawDebug();
	void DrawBoundingBox();
	void BuildPendingBoundingBox();

	virtual void OnWindowActivate(bool active)override;
	virtual void OnMouseDown(UINT msg, WPARAM btnState, int x, int y)override;
	virtual void OnMouseUp(UINT msg, WPARAM btnState, int x, int y)override;
	virtual void OnMouseMove(WPARAM btnState, int x, int y)override;
	virtual void OnMouseWheel(WPARAM wheeldelta)override;
	virtual bool OnKeyboardMessage(HWND hWnd, UINT nMessageID, WPARAM wParam, LPARAM lParam);


	void SetStartCamera(const XMFLOAT3& startPos);
	void CenterMouseCursor();
	void DragEvent();
	bool CanPickForMove(GameObject* object) const;
	void StopMoveIfDestinationBlocked(Player* unit, GameObject* blocker);
	void FollowerKeyEvent();
	void AddPicking();
	void PickingMove();
	bool PickTerrainPoint(int sx, int sy, XMFLOAT3& outPoint);
	void PickingAttackMove();
	void PickingPatrolMove();
	void UIPicking(WPARAM wParam);
	void RsetUIInput();
	void SummonObject();

	void BuildCommandCenterPreview();
	void BeginCommandCenterPlacement();
	void UpdateCommandCenterPreview();
	void CancelCommandCenterPlacement();

	bool CanPlaceCommandCenter(const XMFLOAT3& position) const;

	void RegisterVisionObject(GameObject* obj, int ownerPlayer);

	bool isInTeamVision(GameObject* obj) const;
	bool ShouldRenderObject(GameObject* obj) const;

	void UpdateDarknessCB(const GameTimer& gt);
	void BuildDarknessGeometry();

	void OnKeyboardInput(const GameTimer& gt);
	void AnimateMaterials(const GameTimer& gt);
	void UpdateObjectCBs(const GameTimer& gt);
	//void UpdateSkinnedCBs(const GameTimer& gt);
	void UpdateSkinnedCB(const GameTimer& gt, GameObject* skinnobj);

	void UpdateMaterialCBs(const GameTimer& gt);
	void UpdateMainPassCB(const GameTimer& gt);

	void LoadTextures();
	void BuildRootSignature();
	void BuildDescriptorHeaps();
	void BuildShadersAndInputLayout();
	void BuildShapeGeometry();
	void LoadSkinnedMesh();
	void LoadMeshes();
	void LoadTerrain();
	void BuildPSOs();
	void BuildFrameResources();
	void BuildMaterials();
	void BuildGameObjects();

	void BuildStaticColliders();
	void BuildDynamicColliders();                       
	void ResolveAllCollisions();                        

	void InitPathfinder();
	void BakeTerrainSlopeObstacles();
	bool ClampToWalkable(XMFLOAT3& dest);

	void BuildUICursor();

	void BuildCrystal(const float& x, const float& y, const float& degree);

	void DrawGameObjects(ID3D12GraphicsCommandList* cmdList, const std::vector<GameObject*>& ritems, bool usEnemyBuildingFog);
	void DrawBoundingBox(ID3D12GraphicsCommandList* cmdList, const std::vector<GameObject*>& ritems);

	void DrawButtons(ID3D12GraphicsCommandList* cmdList);

	void ReleseMemory();

	std::array<const CD3DX12_STATIC_SAMPLER_DESC, 6> GetStaticSamplers();

	struct PendingNetworkPath
	{
		std::uint16_t pathVersion = 0;
		std::uint16_t chunkCount = 0;

		std::vector<std::vector<FXYZ>> chunks;
		std::vector<bool> received;
	};
	std::unordered_map<NetworkObjID, PendingNetworkPath> mPendingNetworkPaths;

	std::unordered_map<NetworkObjID, XMFLOAT2> mPositionCorrections;
	void ApplyPositionCorrections(float deltaTime);

	void OnMovePathResult(const SCMovePathResult* p);

	// 송신 헬퍼 (피킹 이동 시 호출)
	void SendMoveRequest(NetworkObjID objNumber, const XMFLOAT3& dest);
	void SendMultiMoveRequest(const std::vector<NetworkObjID>& objNumbers, const XMFLOAT3& dest);
	void SendStopRequest(NetworkObjID objNumber);


	void OnBuildResult(const SCBuildResult* p);

	void SendUnitProduceRequest(unsigned char unitType, const XMFLOAT3& pos);
	void OnUnitProduced(const SCUnitProduced* p);


	void CreateCommandCenterAt(int ownerPlayer, NetworkObjID objNumber, const XMFLOAT3& pos);
	Player* CreateKnightAt(int ownerPlayer, NetworkObjID objNumber, const XMFLOAT3& pos);
	Player* CreateHunterAt(int ownerPlayer, NetworkObjID objNumber, const XMFLOAT3& pos);

	void DoUpgrade();

	NetworkObjID GetNetworkObjNumber(GameObject* obj) const;
	void OnPlayerLeft(const SCPlayerLeft* p);

	void SendAttackRequest(NetworkObjID attackerObj, unsigned char targetOwner, NetworkObjID targetObj);
	void SendAttackMoveRequest(NetworkObjID objNumber, const XMFLOAT3& dest);
	void OnAttackResult(const SCAttackResult* p);
	void PlayHunterShotFx(NetworkObjID attackerObj, GameObject* target);
	void PlayHunterImpactFx(GameObject* target, const XMFLOAT4X4& weaponWorld);
	void UpdateHunterBurstFx(float now);
	void OnObjDead(const SCObjDead* p);
	void UpdateDeadObjects(float deltaTime);
	void RemoveDeadObject(GameObject* object);

	// 화면 좌표에서 적 네트워크 유닛 피킹 (없으면 nullptr)
	GameObject* PickEnemyUnit(int sx, int sy, int& outOwner, NetworkObjID& outObjNum);

private:

	bool mGameStarted = false;

	std::unordered_map<NetworkObjID, GameObject*> mNetworkObjects;

	//static int NetKey(int owner, unsigned char objNumber) {
	//	return owner * 256 + objNumber;
	//}


	void SendLinkRequest();
	void OnLinkResult(const SCLinkResult* p);
	void OnGameStart(const SCGameStart* p);

	// 시작 유닛 1개를 로컬 오브젝트와 연결(또는 생성)
	void BindNetworkUnit(const SCStartUnit& u);

	// 통신용 
	NetworkBridge* mNetworkBridge = nullptr;
	int mMyPlayerNumber = -1;

	void ProcessReceivedPackets();

	// 수신 패킷별 핸들러
	void OnMoveObjResult(const SCMoveObjResult* p);
	void OnMoveMultiResult(const SCMoveMultiResult* p);
	void OnPositionSync(const SCPositionSync* p);
	void OnMoveRejected(const SCMoveRejected* p);
	void OnHackWarning(const SCHackWarning* p);

	// objNumber → GameObject 매핑 (컨테이너에 맞게 구현 필요)
	GameObject* FindNetworkObject(NetworkObjID objNumber);

	// 프레임용
	std::vector<std::unique_ptr<FrameResource>> mFrameResources;
	FrameResource* mCurrFrameResource = nullptr;
	int mCurrFrameResourceIndex = 0;

	UINT mCbvSrvDescriptorSize = 0;

	ComPtr<ID3D12RootSignature> mRootSignature = nullptr;

	ComPtr<ID3D12DescriptorHeap> mSrvDescriptorHeap = nullptr;

	Terrain mTerrain;
	std::unordered_map<std::string, Mesh*> mMeshes;
	std::unordered_map<std::string, std::unique_ptr<Material>> mMaterials;
	std::unordered_map<std::string, std::unique_ptr<Texture>> mTextures;
	std::unordered_map<std::string, ComPtr<ID3DBlob>> mShaders;
	std::unordered_map<std::string, ComPtr<ID3D12PipelineState>> mPSOs;

	std::vector<D3D12_INPUT_ELEMENT_DESC> mInputLayout;
	std::vector<D3D12_INPUT_ELEMENT_DESC> mColorInputLayout;
	std::vector<D3D12_INPUT_ELEMENT_DESC> mSkinnedInputLayout;

	std::vector<D3D12_INPUT_ELEMENT_DESC> mUIInputLayout;
	std::vector<D3D12_INPUT_ELEMENT_DESC> mSelectionInputLayout;
	std::vector<D3D12_INPUT_ELEMENT_DESC> mDarknessInputLayout;


	// 오브젝트 관리용
	std::vector<GameObject*> mAllGameObjects;
	std::vector<GameObject*> mTeamObjects;
	std::vector<GameObject*> mEnemyObjects;

	// 충돌	관리용
	std::vector<BoundingBox> mStaticColliders;          
	std::vector<GameObject*> mDynamicColliders;
	std::vector<PendingBoundingBuild> mPendingBoundingBuilds;
	std::vector<PendingDeadObject> mPendingDeadObjects;

	Pathfinder mPathfinder;

	EffectRenderer mEffects;
	struct HunterBurstFx
	{
		NetworkObjID targetObj;
		float nextShotTime;
		int shotsLeft = 0;
		std::deque<NetworkObjID> queuedTargets;
	};

	std::unordered_map<NetworkObjID, HunterBurstFx> mHunterBurstFx;
	std::unordered_map<NetworkObjID, NetworkObjID> mPendingHunterImpactTargets;

	// UI 관리용
	bool mDarknessEnabled = true;
	bool mPicking = false;
	bool mDragFlag = false;
	bool mRotateFlag = false;
	bool mIgnoreMouseMove = false;
	bool mMouseInputActive = false;
	bool mIgnoreActivationMouseUp = false;

	GameObject* mCommandCenterPreview =	nullptr;
	bool mCommandCenterPlacementActive = false;
	bool mCanPlaceCommandCenter = false;
	XMFLOAT3 mCommandCenterPreviewPosition = XMFLOAT3(0.0f, 0.0f, 0.0f);

	int objCBIndex = 0;
	int skinnedCBIndex = 0;

	FollowerKeyInput mFollowerinput = FollowerKeyInput::None;

	UIKeyInput mUIkey;

	SpecialKeyInput mSpecialKeyinput;

	std::vector<Button*>mButtons;

	//std::vector<RenderItem*> mRitemLayer[(int)RenderLayer::Count];
	std::vector<GameObject*> mRenderLayer[(int)RenderLayer::Count];
	std::vector<GameObject*> mGameObjectLayer[(int)GameObjectLayer::Count];

	PassConstants mMainPassCB;

	bool mDebugMode = false;

	//SkinnedMesh* mSkinnedMesh;

	Player* mPlayer = nullptr;

	bool mFPSmode = false;
	//CamInput input;

	Camera* mMainCamera = nullptr;

	std::vector<Camera*> mSubCamera;
	POINT mStartMousePos;
	POINT mLastMousePos;

	UINT mSkyTexHeapIndex = 0;

	UINT mCursorTexHeapIndex = 0;

	ComPtr<ID3D12Resource> mCursorVB;
	ComPtr<ID3D12Resource> mCursorIB;
	ComPtr<ID3D12Resource> mCursorVBUpload;
	ComPtr<ID3D12Resource> mCursorIBUpload;

	D3D12_VERTEX_BUFFER_VIEW mCursorVBView;
	D3D12_INDEX_BUFFER_VIEW  mCursorIBView;

	RECT GetDragRect() const;


	ComPtr<ID3D12Resource> mSelectionVB;
	ComPtr<ID3D12Resource> mSelectionIB;
	ComPtr<ID3D12Resource> mSelectionVBUpload;
	ComPtr<ID3D12Resource> mSelectionIBUpload;

	D3D12_VERTEX_BUFFER_VIEW mSelectionVBView;
	D3D12_INDEX_BUFFER_VIEW  mSelectionIBView;

	void BuildSelectionGeometry();
	void BuildPickingCircleGeometry();

	ComPtr<ID3D12Resource> mPickingCircleVB;
	ComPtr<ID3D12Resource> mPickingCircleIB;
	ComPtr<ID3D12Resource> mPickingCircleVBUpload;
	ComPtr<ID3D12Resource> mPickingCircleIBUpload;

	D3D12_VERTEX_BUFFER_VIEW mPickingCircleVBView;
	D3D12_INDEX_BUFFER_VIEW mPickingCircleIBView;

	UINT mPickingCircleIndexCount = 0;

	ComPtr<ID3D12Resource> mDarknessVB;
	ComPtr<ID3D12Resource> mDarknessIB;
	ComPtr<ID3D12Resource> mDarknessVBUpload;
	ComPtr<ID3D12Resource> mDarknessIBUpload;

	D3D12_VERTEX_BUFFER_VIEW mDarknessVBView;
	D3D12_INDEX_BUFFER_VIEW  mDarknessIBView;

	D3D12_GPU_DESCRIPTOR_HANDLE mDepthSrvGpuHandle{};
	D3D12_GPU_DESCRIPTOR_HANDLE mHudMapSrv{};
};