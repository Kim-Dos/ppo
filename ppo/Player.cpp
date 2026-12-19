#include "Player.h"

XMFLOAT3 MultipleVelocity(const XMFLOAT3& dir, const XMFLOAT3& scalar)
{
	return XMFLOAT3(dir.x * scalar.x, dir.y * scalar.y, dir.z * scalar.z);
}

Player::Player() :
	GameObject()
{
	InitPlayer();
}

void Player::ChangeLowerState(PlayerState* nextState)
{
	// nextState가 현재 상태와 동일할 경우 상태를 변경하지 않는다.
	if (nextState->GetId() == mCurrentLowerState->GetId()) {
		if (nextState != nullptr)
			delete nextState;
		return;
	}

	// nextState의 id가 범위를 벗어날 경우 현재 상태를 유지한다.
	if ((UINT)nextState->GetId() < 0 || (UINT)nextState->GetId() >= (UINT)StateId::Count) {
		if (nextState != nullptr)
			delete nextState;
		return;
	}

	mCurrentLowerState->Exit(*this);
	delete mCurrentLowerState;
	mCurrentLowerState = nextState;
	mCurrentLowerState->Enter(*this);
}

void Player::ChangeUpperState(PlayerState* nextState)
{
	// nextState가 현재 상태와 동일할 경우 상태를 변경하지 않는다.
	if (nextState->GetId() == mCurrentUpperState->GetId()) {
		if (nextState != nullptr)
			delete nextState;
		return;
	}

	// nextState의 id가 범위를 벗어날 경우 현재 상태를 유지한다.
	if ((UINT)nextState->GetId() < 0 || (UINT)nextState->GetId() >= (UINT)StateId::Count) {
		if (nextState != nullptr)
			delete nextState;
		return;
	}

	mCurrentUpperState->Exit(*this);
	delete mCurrentUpperState;
	mCurrentUpperState = nextState;
	mCurrentUpperState->Enter(*this);
}

Player::Player(const string name, ObjectsType type, XMFLOAT4X4 world, XMFLOAT4X4 texTransform) :
    GameObject(name, type, world, texTransform)
{
	InitPlayer();
}

Player::Player(const string name, ObjectsType type, XMMATRIX world, XMMATRIX texTransform) :
    GameObject(name, type, world, texTransform)
{
	InitPlayer();
}

Player::~Player()
{
	if (mCamera) {
		delete mCamera;
		mCamera = nullptr;
	}

	if (mCurrentLowerState) {
		delete mCurrentLowerState;
		mCurrentLowerState = nullptr;
	}
		
	if (mCurrentUpperState) {
		delete mCurrentUpperState;
		mCurrentUpperState = nullptr;
	}
}

void Player::Update(const GameTimer& gt)
{
	float deltaTime = gt.DeltaTime();

	if (mPathRetryTimer > 0.0f)
	{
		mPathRetryTimer -= deltaTime;
		if (mPathRetryTimer < 0.0f) mPathRetryTimer = 0.0f;
	}

	HandleInput();

	mCurrentLowerState->Update(*this, deltaTime);
	mCurrentUpperState->Update(*this, deltaTime);

	Move(deltaTime);

	// 카메라 이동
	//UpdateCamera();
	//printf("%f\n", mPitch);
	//if (mWeapon) {
	//	SkinnedMesh* tmp = dynamic_cast<SkinnedMesh*>(GetMesh());
	//	mRightHandMatrix = tmp->GetRightHandMatrix();
	//	XMFLOAT4X4 swordMat;
	//	XMStoreFloat4x4(&swordMat, XMLoadFloat4x4(&mWeaponOffsetMat) * XMLoadFloat4x4(&mRightHandMatrix) * XMLoadFloat4x4(&GetWorld()));
	//	mWeapon->SetWorldMat(swordMat);
	//}

	//SetFrameDirty();
}

void Player::Move(const float deltaTime)
{

	// 추락
	mVelocity.y -= mGravity * deltaTime;
	float fallSpeed = sqrt(mVelocity.y * mVelocity.y);
	if ((mVelocity.y * mVelocity.y) > (mMaxVelocityFalling * mMaxVelocityFalling) && mVelocity.y < 0) {
		mVelocity.y = -mMaxVelocityFalling;
	}

	const bool isPathFollowing = mFollowInput == FollowerKeyInput::Move;

	float maxVelocityXZ = isPathFollowing ? mNetworkMoveSpeed : ((GetLowerStateId() == StateId::Run)  ? mMaxVelocityRun	: mMaxVelocityWalk);

	float groundSpeed =	sqrt(mVelocity.x * mVelocity.x + mVelocity.z * mVelocity.z);

	if (groundSpeed > maxVelocityXZ)
	{
		mVelocity.x *= maxVelocityXZ / groundSpeed;
		mVelocity.z *= maxVelocityXZ / groundSpeed;
	}

	// 최대 속도 제한
	// 마찰
	if (!isPathFollowing && groundSpeed > 0.0f)
	{
		XMFLOAT3 friction;

		XMStoreFloat3(&friction, -XMVector3Normalize(XMVectorSet(mVelocity.x, 0.0f, mVelocity.z, 0.0f))	* mFriction	* deltaTime);

		mVelocity.x = (mVelocity.x >= 0.0f)	? max(0.0f, mVelocity.x + friction.x) : min(0.0f, mVelocity.x + friction.x);

		mVelocity.z = (mVelocity.z >= 0.0f) ? max(0.0f, mVelocity.z + friction.z) : min(0.0f, mVelocity.z + friction.z);
	}
	// 위치 변환
	SetPosition(Vector3::Add(GetPosition(), Vector3::ScalarProduct(mVelocity, deltaTime, false)));

}

void Player::Jump()
{
	mIsFalling = true;
	mVelocity.y += mJumpForce;
}

void Player::HandleInput()
{
	mCurrentLowerState->HandleInput(*this, mKeyInput);
	mCurrentUpperState->HandleInput(*this, mKeyInput);
}

void Player::UpdateCamera()
{
	XMVECTOR cameraLook = XMVector3TransformNormal(XMLoadFloat3(&GetLook()), XMMatrixRotationAxis(XMLoadFloat3(&GetRight()), mPitch));

	XMVECTOR playerPosition = XMLoadFloat3(&GetPosition()) + XMLoadFloat3(&mCameraOffsetPosition);
	XMVECTOR cameraPosition = playerPosition - cameraLook * 500.f; // distance는 카메라와 플레이어 사이의 거리

	XMMATRIX viewMatrix = XMMatrixLookAtLH(cameraPosition, playerPosition, XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
	mCamera->LookAt(cameraPosition, playerPosition, XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));

	mCamera->UpdateViewMatrix();
}

void Player::KeyboardInput(float dt)
{
	/*
	mIsRun = false;
	if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
		mIsRun = true;

	XMFLOAT3 velocity;

	if (mIsFalling)
		velocity = Vector3::ScalarProduct(mAcceleration, dt / 2, false);
	else if (mIsRun)
		velocity = Vector3::ScalarProduct(mAcceleration, dt * 2, false);
	else
		velocity = Vector3::ScalarProduct(mAcceleration, dt, false);
	

	if (GetAsyncKeyState('W') & 0x8000)
		mVelocity = Vector3::Add(mVelocity, MultipleVelocity(GetLook(), velocity));

	if (GetAsyncKeyState('S') & 0x8000)
		mVelocity = Vector3::Add(mVelocity, MultipleVelocity(Vector3::ScalarProduct(GetLook(), -1), velocity));

	if (GetAsyncKeyState('D') & 0x8000)
		mVelocity = Vector3::Add(mVelocity, MultipleVelocity(GetRight(), velocity));

	if (GetAsyncKeyState('A') & 0x8000)
		mVelocity = Vector3::Add(mVelocity, MultipleVelocity(Vector3::ScalarProduct(GetRight(), -1), velocity));
	*/
}

void Player::OnKeyboardMessage(UINT nMessageID, WPARAM wParam) 
{
	switch (nMessageID)
	{
	case WM_KEYDOWN:
		switch (wParam)
		{
		case 'W':
			mKeyInput.isPressedW = true;
			break;
		case 'A':
			mKeyInput.isPressedA = true;
			break;
		case 'S':
			mKeyInput.isPressedS = true;
			break;
		case 'D':
			mKeyInput.isPressedD = true;
			break;
		case 'F':
			mKeyInput.isPressedF = true;
			break;
		case VK_SHIFT:
			mKeyInput.isPressedShift = true;
			break;
		case VK_SPACE:
			mKeyInput.isPressedSpaceBar = true;
			break;
		}
		break;
	case WM_KEYUP:
		switch (wParam)
		{
		case 'W':
			mKeyInput.isPressedW = false;
			break;
		case 'A':
			mKeyInput.isPressedA = false;
			break;
		case 'S':
			mKeyInput.isPressedS = false;
			break;
		case 'D':
			mKeyInput.isPressedD = false;
			break;
		case 'F':
			mKeyInput.isPressedF = false;
			break;
		case VK_SHIFT:
			mKeyInput.isPressedShift = false;
			break;
		case VK_SPACE:
			mKeyInput.isPressedSpaceBar = false;
			break;
		}
		break;
	}
}

void Player::MouseInput(float dx, float dy)
{
	Rotate(0.f, dx, 0.f);

	float maxPitchRaidan = XMConvertToRadians(MAX_PLAYER_CAMERA_PITCH);
	mPitch += dy;
	mPitch = (mPitch < -maxPitchRaidan) ? -maxPitchRaidan : (maxPitchRaidan < mPitch) ? maxPitchRaidan : mPitch;

}

void Player::ResetKeyInput()
{
	mKeyInput.isPressedW = false;
	mKeyInput.isPressedA = false;
	mKeyInput.isPressedS = false;
	mKeyInput.isPressedD = false;
	mKeyInput.isPressedF = false;
	mKeyInput.isPressedShift = false;
	mKeyInput.isPressedSpaceBar = false;
}

void Player::FollowerEvent()
{
	if (mFollowInput == FollowerKeyInput::Move) {

		mKeyInput.isPressedW = true;
		ChangeLowerState(new RunPlayerState);
		StateId upper = GetUpperStateId();
		if (upper == StateId::RifleRaise || upper == StateId::RifleFire || upper == StateId::RifleLower)
			ChangeUpperState(new IdleAttackPlayerState);
		//ChangeUpperState(new RunPlayerState);
	}

	else if (mFollowInput == FollowerKeyInput::Attack) {
		ClearPath();
		ResetKeyInput();

		XMFLOAT3 position = GetPosition();
		SetDestination(position);
		SetFinalDestination(position);

		XMFLOAT3 velocity = GetVelocity();
		velocity.x = 0.0f;
		velocity.z = 0.0f;
		SetVelocity(velocity);

		if (GetLowerStateId() !=StateId::Idle) {
			ChangeLowerState( new IdlePlayerState);
		}

		if (GetNetworkObjType() != ObjType::Hunter &&  GetUpperStateId() != StateId::MeleeAttack)
		{
			SetAttacking(true);

			ChangeUpperState(new MeleeAttackPlayerState);
		}

		mFollowInput = FollowerKeyInput::None;
	}
}

bool Player::PlayRifleUpperState(StateId state, float playbackSeconds)
{
	if (GetNetworkObjType() != ObjType::Hunter || GetCurrentHP() <= 0) return false;

	const char* clip = nullptr;
	switch (state)
	{
	case StateId::RifleRaise: clip = "RifleRaise"; break;
	case StateId::RifleFire: clip = "MeleeAttack1"; break;
	case StateId::RifleLower: clip = "RifleLower"; break;
	default: return false;
	}

	SkinnedMesh* mesh = dynamic_cast<SkinnedMesh*>(GetMesh());
	if (mesh == nullptr) return false;

	const float duration = mesh->GetAnimationDuration(clip);
	if (!std::isfinite(duration) || duration <= 0.001f) return false;

	float endTime = duration - 0.001f;
	if (state == StateId::RifleFire)
		endTime = (std::min)(endTime, 0.40f);

	if (GetUpperStateId() == state)
	{
		static_cast<RifleUpperPlayerState*>(mCurrentUpperState)->Restart();
		return true;
	}

	float speed = (playbackSeconds > 0.0f) ? endTime / playbackSeconds : 1.0f;
	ChangeUpperState(new RifleUpperPlayerState(state, clip, endTime, speed));
	return GetUpperStateId() == state;
}

void RifleUpperPlayerState::Update(Player& player, const float deltaTime)
{
	animationTime = (std::min)(animationTime + deltaTime * mSpeed, mEndTime);

	if (id == StateId::RifleLower && animationTime >= mEndTime)
		player.ChangeUpperState(new IdleAttackPlayerState);
}

vector<string> Player::GetAnimationName()
{
	vector<string> lowerAnimationName = mCurrentLowerState->GetAnimationName();
	vector<string> upperAnimationName = mCurrentUpperState->GetAnimationName();

	if (upperAnimationName[0] == "Idle") {
		return lowerAnimationName;
	}
	else {
		return upperAnimationName;
	}

	return mCurrentLowerState->GetAnimationName();
}

void Player::FaceTarget(const XMFLOAT3& targetPosition)
{
	XMFLOAT3 currentPosition = GetPosition();

	float directionX = targetPosition.x - currentPosition.x;

	float directionZ = targetPosition.z - currentPosition.z;

	float lengthSquared = directionX * directionX + directionZ * directionZ;

	if (lengthSquared <= 0.0001f) return;

	float targetYaw = atan2f(directionX, directionZ);

	XMFLOAT3 look = GetLook();

	float currentYaw = atan2f(look.x, look.z);

	float deltaYaw = targetYaw - currentYaw;

	while (deltaYaw > XM_PI) deltaYaw -= XM_2PI;

	while (deltaYaw < -XM_PI) deltaYaw += XM_2PI;

	XMFLOAT3 axis = XMFLOAT3(0.0f, 1.0f, 0.0f);

	Rotate(&axis, deltaYaw);
}

void Player::TurnTowards(const XMFLOAT3& targetPosition, float deltaTime)
{
	XMFLOAT3 currentPosition = GetPosition();

	float directionX = targetPosition.x - currentPosition.x;

	float directionZ = targetPosition.z - currentPosition.z;

	float lengthSquared = directionX * directionX + directionZ * directionZ;

	if (lengthSquared <= 0.0001f) return;

	float targetYaw = atan2f(directionX, directionZ);

	XMFLOAT3 look = GetLook();

	float currentYaw = atan2f(look.x, look.z);

	float deltaYaw = targetYaw - currentYaw;

	while (deltaYaw > XM_PI) deltaYaw -= XM_2PI;

	while (deltaYaw < -XM_PI) deltaYaw += XM_2PI;

	float maxTurnAngle = mTurnSpeed * deltaTime;

	if (deltaYaw > maxTurnAngle) deltaYaw = maxTurnAngle;
	else if (deltaYaw < -maxTurnAngle) deltaYaw = -maxTurnAngle;

	XMFLOAT3 axis = XMFLOAT3(0.0f, 1.0f, 0.0f);

	Rotate(&axis, deltaYaw);
}

void Player::SetWeaponMatrix()
{
	if (!mWeapon) return;

	mRightHandMatrix = dynamic_cast<SkinnedMesh*>(GetMesh())->GetRightHandMatrix();

	XMMATRIX weaponMatrix = XMLoadFloat4x4(&mWeaponOffsetMat) * XMLoadFloat4x4(&mRightHandMatrix);

	XMFLOAT4X4 playerWorld = GetWorld();
	XMFLOAT4X4 weaponWorld;
	XMStoreFloat4x4(&weaponWorld, weaponMatrix * XMLoadFloat4x4(&playerWorld));

	mWeapon->SetWorldMat(weaponWorld);
}

void Player::SetPath(const std::vector<XMFLOAT3>& path)
{
	mPathWaypoints.clear();

	// 첫 번째 waypoint (현재 위치 근처)는 스킵
	for (size_t i = 1; i < path.size(); ++i)
	{
		mPathWaypoints.push_back(path[i]);
	}

	// 첫 waypoint를 destination으로 설정
	if (!mPathWaypoints.empty())
	{
		mDestination = mPathWaypoints.front();
	}
}

XMFLOAT3 Player::GetCurrentWaypoint() const
{
	if (mPathWaypoints.empty())
		return mDestination;
	return mPathWaypoints.front();
}

void Player::AdvanceWaypoint()
{
	if (mPathWaypoints.empty()) return;

	mPathWaypoints.pop_front();

	if (!mPathWaypoints.empty())
	{
		// 다음 waypoint를 destination으로
		mDestination = mPathWaypoints.front();
	}
	// 마지막 waypoint를 지나면 자연스럽게 mDestination에서 멈춤
}

void Player::InitPlayer()
{
	// Set Camera
	mCamera = new Camera();

	mCameraOffsetPosition = XMFLOAT3(0.0f, 100.0f, 20.0f);
	UpdateCamera();

	mCurrentLowerState = new IdlePlayerState;
	mCurrentLowerState->Enter(*this);
	mCurrentUpperState = new IdleAttackPlayerState;
	mCurrentUpperState->Enter(*this);

	XMStoreFloat4x4(&mWeaponOffsetMat, XMMatrixRotationRollPitchYaw(XMConvertToRadians(-10.0f), XMConvertToRadians(90.0f), XMConvertToRadians(0.0f)) * XMMatrixTranslation(-10.0f, 10.0f, -2.0f));
}

void OnGroundPlayerState::HandleInput(Player& player, KeyInput keyInput)
{
	moveX = 0, moveY = 0;
	// 이동 처리
	if (keyInput.isPressedW) {
		moveY++;
	}
	if (keyInput.isPressedS) {
		moveY--;
	}
	if (keyInput.isPressedA) {
		moveX--;
	}
	if (keyInput.isPressedD) {
		moveX++;
	}



	if (keyInput.isPressedSpaceBar) {
		if (!player.IsFalling() && player.GetLowerStateId() != StateId::Jump) {
			player.ChangeLowerState(new JumpPlayerState);
		}
	}
	else if (moveX != 0 || moveY != 0) {
		if (moveY == 1 /*&& keyInput.isPressedShift*/) {
			if (player.GetLowerStateId() != StateId::Run) {
				animationTime = 0.0f;
				player.ChangeLowerState(new RunPlayerState);
			}
		}
		else {
			//if (player.GetLowerStateId() != StateId::Walk) {
			//	animationTime = 0.0f;
			//	player.ChangeLowerState(new WalkPlayerState);
			//}
		}
	}
	else {
		if (player.GetLowerStateId() != StateId::Idle && player.GetLowerStateId() != StateId::Land)
			player.ChangeLowerState(new IdlePlayerState);
	}
}

void OnGroundPlayerState::Update(Player& player, const float deltaTime)
{
	PlayerState::Update(player, deltaTime);
	followkeyinput = player.GetFollowerKey();

	if (followkeyinput == FollowerKeyInput::None)
	{
		float velocity;
		if (player.GetLowerStateId() == StateId::Run) {
		velocity = 2 * player.GetAcc() * deltaTime;
		}
		else {
		velocity = player.GetAcc() * deltaTime;
		}

		XMFLOAT3 movementDir;
		XMStoreFloat3(&movementDir, XMVector3Normalize((XMLoadFloat3(&player.GetLook()) * moveY) + (XMLoadFloat3(&player.GetRight()) * moveX)));

		XMFLOAT3 newVelocity = Vector3::Add(player.GetVelocity(), Vector3::ScalarProduct(movementDir, velocity, false));
		player.SetVelocity(newVelocity);
	}
	else if (followkeyinput == FollowerKeyInput::Move) {
		XMVECTOR curPos = XMLoadFloat3(&player.GetPosition());

		// ★ 변경: destination 대신 현재 waypoint를 목표로
		XMFLOAT3 currentTarget = player.HasPath()
			? player.GetCurrentWaypoint()
			: player.GetDestination();

		XMVECTOR destPos = XMLoadFloat3(&currentTarget);
		XMVECTOR direction = XMVectorSubtract(destPos, curPos);
		direction = XMVector3Normalize(direction);
		XMFLOAT3 dir3f;
		XMStoreFloat3(&dir3f, direction);
		player.SetVelocity(MultipleVelocity(dir3f, XMFLOAT3(1000.f, 1000.f, 1000.f)));

		// 방향 회전 설정 (기존 코드 그대로)
		player.TurnTowards(currentTarget, deltaTime);
		//player.FaceTarget(currentTarget);

		// ★ 변경: waypoint 도착 판정
		float distToTarget = Vector3::DistanceBetweenPoints(currentTarget, player.GetPosition());

		if (distToTarget <= 30.0f)  // waypoint 도착 반경 (셀 크기에 맞게 조정)
		{
			if (player.HasPath())
			{
				// 다음 waypoint로 진행
				player.AdvanceWaypoint();

				// 마지막 waypoint도 지났으면 (경로 끝) → 정지
				if (!player.HasPath())
				{
					// 최종 destination까지 거리 체크
					float distToFinal = Vector3::DistanceBetweenPoints(
						player.GetDestination(), player.GetPosition());

					if (distToFinal <= 30.0f)
					{
						player.ResetKeyInput();
						player.SetFollowerKeyInput(FollowerKeyInput::None);
						player.ChangeLowerState(new IdlePlayerState);
						player.ChangeUpperState(new IdlePlayerState);
					}
					// 아직 최종 목적지가 멀면 직선 이동 계속
				}
			}
			else
			{
				// waypoint 없이 직선 이동 중 → 기존 도착 판정
				player.ResetKeyInput();
				player.SetFollowerKeyInput(FollowerKeyInput::None);
				player.ChangeLowerState(new IdlePlayerState);
				player.ChangeUpperState(new IdlePlayerState);
			}
		}
	}
}

void OnAirPlayerState::HandleInput(Player& player, KeyInput keyInput)
{
	moveX = 0, moveY = 0;
	if (keyInput.isPressedW) {
		moveY++;
	}
	if (keyInput.isPressedS) {
		moveY--;
	}
	if (keyInput.isPressedA) {
		moveX--;
	}
	if (keyInput.isPressedD) {
		moveX++;
	}
}

void OnAirPlayerState::Update(Player& player, const float deltaTime)
{
	PlayerState::Update(player, deltaTime);

	float velocity = player.GetAcc() * deltaTime;

	XMFLOAT3 movementDir;
	XMStoreFloat3(&movementDir, XMVector3Normalize((XMLoadFloat3(&player.GetLook()) * moveY) + (XMLoadFloat3(&player.GetRight()) * moveX)));


	XMFLOAT3 newVelocity = Vector3::Add(player.GetVelocity(), Vector3::ScalarProduct(movementDir, velocity, false));
	player.SetVelocity(newVelocity);

	if (!player.IsFalling()) {
		player.ChangeLowerState(new LandingPlayerState);
	}
}

void JumpPlayerState::Update(Player& player, const float deltaTime)
{
	OnAirPlayerState::Update(player, deltaTime);

	float animationDuration;
	Mesh* mesh = dynamic_cast<SkinnedMesh*>(player.GetMesh());
	if (mesh) {
		animationDuration = mesh->GetAnimationDuration("Jump");
	}
	else {
		animationDuration = 0.0f;
	}

	if (animationTime > animationDuration) {
		animationTime = 0.0f;
		player.ChangeLowerState(new FallingPlayerState);
	}
}

void JumpPlayerState::Enter(Player& player)
{
	animationTime = 0.0f;
	player.Jump();
}

void LandingPlayerState::Update(Player& player, const float deltaTime)
{
	OnGroundPlayerState::Update(player, deltaTime);

	float animationDuration;
	Mesh* mesh = dynamic_cast<SkinnedMesh*>(player.GetMesh());
	if (mesh) {
		animationDuration = mesh->GetAnimationDuration("Landing");
	}
	else {
		animationDuration = 0.0f;
	}

	if (animationTime > animationDuration - 0.1f) {
		animationTime = 0.0f;
		player.ChangeLowerState(new IdlePlayerState);
	}
}

void AttackPlayerState::HandleInput(Player& player, KeyInput keyInput)
{
	if (keyInput.isPressedF) {
		if (player.GetUpperStateId() != StateId::MeleeAttack) {
			animationTime = 0.0f;
			player.SetAttacking(true);
			player.ChangeUpperState(new MeleeAttackPlayerState);
		}
	}
}

void AttackPlayerState::Update(Player& player, const float deltaTime)
{
	PlayerState::Update(player, deltaTime);
}

void MeleeAttackPlayerState::Update(Player& player, const float deltaTime)
{
	AttackPlayerState::Update(player, deltaTime);

	float animationDuration;
	Mesh* mesh = dynamic_cast<SkinnedMesh*>(player.GetMesh());
	if (mesh) {
		animationDuration = mesh->GetAnimationDuration("MeleeAttack1");
	}
	else {
		animationDuration = 0.0f;
	}

	if (animationTime > animationDuration - 0.1f) {
		animationTime = 0.f;
		player.SetAttacking(false);
		player.ChangeUpperState(new IdleAttackPlayerState);
	}
}

void DeathPlayerState::Update(Player& player, const float deltaTime)
{
	PlayerState::Update(player, deltaTime);

	SkinnedMesh* mesh = dynamic_cast<SkinnedMesh*>(player.GetMesh());

	if (mesh == nullptr) return;

	float animationDuration = mesh->GetAnimationDuration("Death");

	if (animationDuration <= 0.0f) return;

	float lastFrameTime = animationDuration > 0.001f ? animationDuration - 0.001f : 0.0f;

	if (animationTime > lastFrameTime) {
		animationTime = lastFrameTime;
	}
}