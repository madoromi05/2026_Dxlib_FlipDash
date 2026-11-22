#pragma once
#include "Scene/BattleScene/Character/Animation/AnimationController.h"
#include "DrawInterface/IDrawable.h"
#include "EnemyAnimState.h"
#include "Collider/AabbCollider.h"
#include <memory>

class Map;

// 敵キャラクター1体を管理する抽象基底クラス。
// HP管理・アニメーション・描画の共通処理を担い、
// 物理演算・移動ロジックは派生クラスに委譲する。
//
// 使い方: construct -> Initialize() -> 毎フレーム Update()/Draw()
// IsDead() が true になったらシーン側で削除する。
//
// 踏み判定はシーン側（GameScene 等）で行い、踏まれた際に TakeDamage() を呼ぶこと。
class EnemyCharacter : public IDrawable
{
public:
#ifdef NDEBUG
	static constexpr bool kIsDebugDraw = false;
#else
	static constexpr bool kIsDebugDraw = true;
#endif
	struct PlayerPosition
	{
		float x = 0.0f;
		float y = 0.0f;
		int playerId = -1;
	};

	// playerを見つけ時待機するコード
	static constexpr int kAlertFrames = 60;
	EnemyCharacter();
	~EnemyCharacter() override = default;

	EnemyCharacter( const EnemyCharacter& ) = delete;
	EnemyCharacter& operator=( const EnemyCharacter& ) = delete;
	void Initialize( float spawnX, float spawnY, int hp = 5 , int enemyId = -1);
	void Update( Map* map, const std::vector<PlayerPosition>& players, float deltaTime );
	void UpdateRemote( float deltaTime );
	void Draw( float cameraX, float cameraY ) const override;
	void SyncHpFromServer( int serverHp );

	bool TakeDamage( int damage = 1 );
	bool IsDead()       const { return m_isDead; }
	bool  IsFacingLeft() const { return IsFacingLeftImpl(); }
	bool IsAlerting()   const { return m_alertTimer > 0; }

	int GetHp() const { return m_hp; }
	int GetEnemyId() const { return m_enemyId; }

	const AabbCollider& GetBodyCollider() const { return GetBodyColliderImpl(); }

	float GetX() const { return GetXImpl(); }
	float GetY() const { return GetYImpl(); }

	// ゲストがサーバーから受け取った座標を直接セットする。
	// ホスト側では呼ばないこと。
	void SetPosition( float x, float y ) { SetPositionImpl( x, y ); }
	// ゲストからサーバー
	void SetAlerting( bool isAlerting )
	{
		m_alertTimer = isAlerting ? kAlertFrames : 0;
	}
protected:
	virtual int   GetDrawWidth()  const = 0;
	virtual int   GetDrawHeight() const = 0;

	// Initialize から最初に呼ぶ。派生クラス固有の位置と状態をスポーン時の値に戻す
	virtual void  InitializeImpl( float spawnX, float spawnY ) = 0;

	// 派生クラスが AnimationController に設定を渡す。
	virtual void  InitializeAnimation() = 0;

	// IEnemyMovement 相当の純粋仮想メソッド群。
	virtual void  UpdatePhysics( Map* map, float deltaTime ) = 0;
	virtual void  Move( Map* map, float playerX, float playerY, bool isAlive, float deltaTime ) = 0;
	virtual void  UpdateColliderPosition() = 0;
	virtual float GetXImpl()         const = 0;
	virtual float GetYImpl()         const = 0;
	virtual bool  IsFacingLeftImpl() const = 0;
	virtual const AabbCollider& GetBodyColliderImpl() const = 0;

	// 派生クラスから AnimationController を操作できるよう公開する。
	AnimationController<EnemyAnimState> m_animController;
	virtual float GetDetectionRange() const = 0;
	virtual void SetPositionImpl( float x, float y ) = 0;
private:
	void UpdateAnimationState();
	void DrawDebugCollider( float cameraX, float cameraY ) const;
	PlayerPosition ResolveTargetPlayer(
		const std::vector<PlayerPosition>& players );
	int  m_hp;
	int  m_enemyId;
	bool m_isChasing;
	bool m_isDead;
	int  m_alertTimer;
	int  m_targetPlayerIndex;
	int  m_alertImageHandle;
};
