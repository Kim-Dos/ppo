#pragma once

#include "Camera.h"
#include "GameObject.h"
#include "SkinnedMesh.h"
#include <deque>
#include <map>

#define MAX_PLAYER_CAMERA_PITCH 85.0f

class Player;

struct KeyInput
{
	bool isPressedW = false;
	bool isPressedA = false;
	bool isPressedS = false;
	bool isPressedD = false;
	bool isPressedSpaceBar = false;
	bool isPressedShift = false;
	bool isPressedF = false;
};

namespace PlayerConstance
{
	const float MAX_VELOCITY_WALK = 1.8f;
	const float MAX_VELOCITY_RUN = 6.0f;
	const float MAX_VELOCITY_FALLING = 10.0f;
}

enum class StateId : UINT
{
	Defalut = 0,
	Idle,
	Walk,
	Run,
	Jump,
	Fall,
	Land,
	MeleeAttack,
	Death,
	RifleRaise,
	RifleFire,
	RifleLower,
	Count
};

class PlayerState
{
public:
	PlayerState() { id = StateId::Defalut; }
	virtual ~PlayerState() {}

	virtual void HandleInput(Player& player, KeyInput input) {}
	virtual void Enter(Player& player) {}
	virtual void Update(Player& player, const float deltaTime) { animationTime += deltaTime; }
	virtual void Exit(Player& player) {}
	virtual vector<string> GetAnimationName() = 0;

	StateId GetId() { return id; }
	float GetAnimationTime() { return animationTime; }
protected:
	StateId id;
	float animationTime = 0.f;
};

class Player : public GameObject
{
public:
	Player();
	Player(const string name, ObjectsType type, XMFLOAT4X4 world, XMFLOAT4X4 texTransform);
	Player(const string name, ObjectsType type, XMMATRIX world, XMMATRIX texTransform);
	~Player();

	virtual void Update(const GameTimer& gt);
	void HandleInput();
	void Move(const float deltaTime);
	void Jump();
	void UpdateCamera();

	void KeyboardInput(float dt);
	void OnKeyboardMessage(UINT nMessageID, WPARAM wParam);
	void MouseInput(float dx, float dy);

	void ResetKeyInput();

	void SetDestination(XMFLOAT3 destination) { mDestination = destination; }
	XMFLOAT3 GetDestination() { return mDestination; }
	void SetFinalDestination(const XMFLOAT3& dest) { mFinalDestination = dest; }
	XMFLOAT3 GetFinalDestination() const { return mFinalDestination; }


	void FollowerEvent();
	void SetFollowerKeyInput(FollowerKeyInput x) { mFollowInput = x; }
	FollowerKeyInput GetFollowerKey() { return mFollowInput; }

	bool PlayRifleUpperState(StateId state, float playbackSeconds = 0.0f);

	Camera* GetCamera() { return mCamera; }

	void ChangeUpperState(PlayerState* nextState);
	void ChangeLowerState(PlayerState* nextState);
	StateId GetLowerStateId() { return mCurrentLowerState->GetId(); }
	StateId GetUpperStateId() { return mCurrentUpperState->GetId(); }

	float GetUpperAnimationTime() { return mCurrentUpperState->GetAnimationTime(); }
	float GetLowerAnimationTime() { return mCurrentLowerState->GetAnimationTime(); }
	vector<string> GetAnimationName();
	vector<string> GetUpperAnimationName() { return mCurrentUpperState->GetAnimationName(); }
	vector<string> GetLowerAnimationName() { return mCurrentLowerState->GetAnimationName(); }
	void SetVelocity(XMFLOAT3 velocity) { mVelocity = velocity; }
	XMFLOAT3 GetVelocity() { return mVelocity; }

	float GetAcc() { return mAcceleration; }

	void SetFalling(bool isFalling) { mIsFalling = isFalling; }
	bool IsFalling() { return mIsFalling; }

	void SetAttacking(bool isAttacking) { mIsAttacking = isAttacking; }
	bool IsAttacking() { return mIsAttacking; }

	void FaceTarget(const XMFLOAT3& targetPosition);
	void TurnTowards(const XMFLOAT3& targetPosition, float deltaTime);

	void SetWeapon(GameObject* weapon) { mWeapon = weapon; }
	void SetWeaponOffset(const XMMATRIX& offset){ XMStoreFloat4x4(&mWeaponOffsetMat, offset); }
	void SetWeaponMatrix();
	GameObject* GetWeapon() { return mWeapon; }

	float GetPitch() { return mPitch; }

	const float mMaxVelocityWalk = 120.0f;
	const float mMaxVelocityRun = 400.0f;
	const float mMaxVelocityFalling = 1000.0f;

	void SetPath(const std::vector<XMFLOAT3>& path);
	bool HasPath() const { return !mPathWaypoints.empty(); }
	void ClearPath() { mPathWaypoints.clear(); }
	XMFLOAT3 GetCurrentWaypoint() const;
	void AdvanceWaypoint();
	bool CanRetryPath() const { return mPathRetryTimer <= 0.0f; }
	void ResetPathRetryTimer() { mPathRetryTimer = PATH_RETRY_COOLDOWN; }

	void SetNetworkMoveSpeed(float speed) { mNetworkMoveSpeed = speed; }
	float GetNetworkMoveSpeed() const { return mNetworkMoveSpeed; }


private:
	void InitPlayer();

	float mPitch = 0.0f;
	
	XMFLOAT3 mVelocity = XMFLOAT3(0.0f, 0.0f, 0.0f);
	float mAcceleration = 400.0f;
	float mTurnSpeed = XMConvertToRadians(540.f);

	float mJumpForce = 500.0f;
	float mGravity = 0.f;
	bool mIsFalling = false;
	bool mIsAttacking = false;
	float mFriction = 400.f;

	float mNetworkMoveSpeed = MAX_MOVE_SPEED; // 네트워크 이동 속도

	float mPathRetryTimer = 0.0f;
	static constexpr float PATH_RETRY_COOLDOWN = 1.0f;
	std::deque<XMFLOAT3> mPathWaypoints;   // A* 경로의 waypoint 목록
	float mWaypointArriveRadius = 30.0f;    // waypoint 도착 판정 거리

	XMFLOAT3 mDestination = XMFLOAT3(0.0f, 0.0f, 0.0f);
	XMFLOAT3 mFinalDestination = XMFLOAT3(0.0f, 0.0f, 0.0f);
	FollowerKeyInput mFollowInput = FollowerKeyInput::None;

	Camera* mCamera = nullptr;
	XMFLOAT3 mCameraOffsetPosition = XMFLOAT3(0.0f, 0.0f, 0.0f);

	KeyInput mKeyInput;

	PlayerState* mCurrentLowerState = nullptr;
	PlayerState* mCurrentUpperState = nullptr;

	GameObject* mWeapon = nullptr;
	XMFLOAT4X4 mWeaponOffsetMat = Matrix4x4::Identity();

	XMFLOAT4X4 mRightHandMatrix = Matrix4x4::Identity();
};

class OnGroundPlayerState : public PlayerState {
public:
	virtual void HandleInput(Player& player, KeyInput keyInput);
	virtual void Update(Player& player, const float deltaTime);
protected:
	int moveX = 0, moveY = 0;
	FollowerKeyInput followkeyinput = FollowerKeyInput::None;
};

class OnAirPlayerState : public PlayerState {
public:
	virtual void HandleInput(Player& player, KeyInput keyInput);
	virtual void Update(Player& player, const float deltaTime);
protected:
	int moveX = 0, moveY = 0;
};

class IdlePlayerState : public OnGroundPlayerState
{
public:
	IdlePlayerState() { id = StateId::Idle; }
	virtual vector<string> GetAnimationName() { return vector<string>{"Idle"}; }
};

class WalkPlayerState : public OnGroundPlayerState
{
public:
	WalkPlayerState() { id = StateId::Walk; }
	virtual vector<string> GetAnimationName()
	{
		vector<string> animationNames;
		if (moveY == 1) {
			animationNames.push_back("WalkForward");
			if (moveX == 1) {
				animationNames.push_back("WalkRight1");
			}
			else if (moveX == -1) {
				animationNames.push_back("WalkLeft1");
			}
		}
		else if (moveY == -1) {
			animationNames.push_back("WalkBack");
			if (moveX == 1) {
				animationNames.push_back("WalkRight2");
			}
			else if (moveX == -1) {
				animationNames.push_back("WalkLeft2");
			}
		}
		else {
			if (moveX == 1) {
				animationNames.push_back("WalkRight1");
			}
			else if (moveX == -1) {
				animationNames.push_back("WalkLeft1");
			}
			else {
				animationNames.push_back("Idle");
			}
		}

		return animationNames;
	}
};

class RunPlayerState : public OnGroundPlayerState
{
public:
	RunPlayerState() { id = StateId::Run; }
	virtual vector<string> GetAnimationName() 
	{ 
		vector<string> animationNames = { "RunForward" };

		if (moveX == 1) {
			animationNames.push_back("WalkRight1");
		}
		else if (moveX == -1) {
			animationNames.push_back("WalkLeft1");
		}

		return animationNames;
	}
};

class JumpPlayerState : public OnAirPlayerState
{
public:
	JumpPlayerState() { id = StateId::Jump; }
	virtual void Enter(Player& player);
	virtual vector<string> GetAnimationName() { return vector<string>{"Jump"}; }
	virtual void Update(Player& player, const float deltaTime);
protected:
	bool oneJump = false;
};

class FallingPlayerState : public OnAirPlayerState
{
public:
	FallingPlayerState() { id = StateId::Fall; }
	virtual void Enter(Player& player) { animationTime = 0.f; }
	virtual vector<string> GetAnimationName() { return vector<string>{"Falling"}; }
};

class LandingPlayerState : public OnGroundPlayerState
{
public:
	LandingPlayerState() { id = StateId::Land; }
	virtual void Enter(Player& player) { animationTime = 0.f; }
	virtual vector<string> GetAnimationName() { return vector<string>{"Landing"}; }
	virtual void Update(Player& player, const float deltaTime);
};

class AttackPlayerState : public PlayerState
{
public:
	virtual void HandleInput(Player& player, KeyInput keyInput);
	virtual void Update(Player& player, const float deltaTime);
};

class IdleAttackPlayerState : public AttackPlayerState
{
public:
	IdleAttackPlayerState() { id = StateId::Idle; }
	virtual vector<string> GetAnimationName() { return vector<string>{"Idle"}; }
};

class MeleeAttackPlayerState : public AttackPlayerState
{
public:
	MeleeAttackPlayerState() { id = StateId::MeleeAttack; }
	virtual void Update(Player& player, const float deltaTime);
	virtual vector<string> GetAnimationName() { return vector<string>{"MeleeAttack1"}; }
};

class DeathPlayerState : public PlayerState
{
public:
	DeathPlayerState() { id = StateId::Death; }

	virtual void Update(Player& player, const float deltaTime);
	virtual vector<string> GetAnimationName() { return vector<string>{"Death"}; }
};

class RifleUpperPlayerState : public PlayerState
{
public:
	RifleUpperPlayerState(StateId state, const char* clip, float endTime, float speed)
		: mClip(clip), mEndTime(endTime), mSpeed(speed)
	{
		id = state;
	}

	void Restart() { animationTime = 0.0f; }
	void Update(Player& player, const float deltaTime) override;
	vector<string> GetAnimationName() override { return { mClip }; }

private:
	const char* mClip;
	float mEndTime;
	float mSpeed;
};

class TopPlayer : public Actor {

};

/*
class PlayerStateIdle : public PlayerState
{
public:
	PlayerStateIdle() { mId = StateId::Idle; }

	void Enter(Player& player) override {}
	void Update(Player& player, const float deltaTime) override {}
	void Exit(Player& player) override {}
};

class PlayerStateWalk : public PlayerState
{
public:
	PlayerStateWalk() { mId = StateId::Walk; }

	void Enter(Player& player) override {}
	void Update(Player& player, const float deltaTime) override {}
	void Exit(Player& player) override {}
};

class PlayerStateRun : public PlayerState
{
public:
	PlayerStateRun() { mId = StateId::Run; }

	void Enter(Player& player) override {}
	void Update(Player& player, const float deltaTime) override {}
	void Exit(Player& player) override {}
};

class PlayerStateLand : public PlayerState
{
public:
	PlayerStateLand() { mId = StateId::Land; }

	void Enter(Player& player) override
	{
		player.SetAnimationTime();
	}
	void Update(Player& player, const float deltaTime) override
	{
		if (player.GetAnimationTime() > 0.85f) {
			player.SetAnimationTime();
			player.ChangeState(new PlayerStateIdle);
		}
	}
	void Exit(Player& player) override {}
};

class PlayerStateFall : public PlayerState
{
public:
	PlayerStateFall() { mId = StateId::Fall; }

	void Enter(Player& player) override {}
	void Update(Player& player, const float deltaTime) override
	{
		if (!player.IsFalling()) {
			player.SetAnimationTime();
			player.ChangeState(new PlayerStateLand);
		}
	}
	void Exit(Player& player) override {}
};

class PlayerStateJump : public PlayerState
{
public:
	PlayerStateJump() { mId = StateId::Jump; }

	virtual void Enter(Player& player) override
	{
		player.SetAnimationTime();
	}
	virtual void Update(Player& player, const float deltaTime) override
	{
		if (player.GetAnimationTime() > 0.85f) {
			player.SetAnimationTime();
			player.ChangeState(new PlayerStateFall);
		}
	}
	virtual void Exit(Player& player) override {}
};

class PlayerStateAttack : public PlayerState
{
public:
	PlayerStateAttack() { mId = StateId::Attack1; }

	virtual void Enter(Player& player) override
	{
		player.SetAnimationTime();
	}
	virtual void Update(Player& player, const float deltaTime) override
	{
		if (player.GetAnimationTime() > 0.85f) {
			player.SetAnimationTime();
			player.ChangeState(new PlayerStateIdle);
		}
	}
	virtual void Exit(Player& player) override {}
};*/
