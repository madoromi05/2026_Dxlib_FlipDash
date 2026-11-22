#include "EnemyCharacter.h"
#include "ResourcePath.h"
#include "Scene/BattleScene/Map/Map.h"
#include "DxLib.h"
#include <limits>

EnemyCharacter::EnemyCharacter()
	: m_enemyId( -1 )
	, m_hp( 0 )
	, m_isDead( false )
	, m_isChasing(false)
	, m_alertTimer( 0 )
	, m_targetPlayerIndex( -1 )
	, m_alertImageHandle( -1 )
{
	m_alertImageHandle = LoadGraph( ResourcePath::Enemy::kAlert );
}

void EnemyCharacter::Initialize(
	float spawnX, float spawnY, int hp, int enemyId )
{
	InitializeImpl( spawnX, spawnY );
	m_enemyId = enemyId;
	m_hp = hp;
	m_isDead = false;
	m_isChasing = false;
	m_alertTimer = 0;
	m_targetPlayerIndex = -1;
	InitializeAnimation();
}

void EnemyCharacter::Update(
	Map* map,
	const std::vector<PlayerPosition>& players,
	float deltaTime )
{
	if (m_isDead) return;

	UpdatePhysics( map, deltaTime );

	// 最も近いプレイヤーの座標を選択する。
	const PlayerPosition target = ResolveTargetPlayer( players );

	if ( m_hp > 0)
	{
		const float dx = target.x - GetXImpl();
		const float dy = target.y - GetYImpl();
		const float dist = std::sqrt( dx * dx + dy * dy );
		if (!m_isChasing && dist <= GetDetectionRange())
		{
			m_alertTimer = kAlertFrames;
			m_isChasing = true;
		}
		else if (m_isChasing && dist > GetDetectionRange())
		{
			m_isChasing = false;
			m_targetPlayerIndex = -1;
		}
	}

	if (m_alertTimer > 0)
	{
		--m_alertTimer;
	}
	else if (m_isChasing)
	{
		Move( map, target.x, target.y, /*isAlive=*/ m_hp > 0, deltaTime );
	}
	UpdateColliderPosition();
	UpdateAnimationState();
	m_animController.Update();

	if (m_hp <= 0)
	{
		m_isDead = true;
	}
}

// ゲストが呼ぶ。移動計算をスキップしアニメーション・死亡判定のみ行う。
void EnemyCharacter::UpdateRemote( float deltaTime )
{
	if (m_isDead) return;

	UpdateColliderPosition();
	UpdateAnimationState();
	m_animController.Update();

	if (m_hp <= 0)
	{
		m_isDead = true;
	}
}

bool EnemyCharacter::TakeDamage( int damage)
{
	if (m_isDead) return false;

	m_hp -= damage;

	if (m_hp <= 0)
	{
		m_isDead = true;
		return true;
	}

	m_animController.ChangeState( EnemyAnimState::Damaged );
	return false;
}

void EnemyCharacter::SyncHpFromServer( int serverHp )
{
	if (m_isDead) return;

	m_hp = serverHp;

	if (m_hp <= 0)
	{
		m_isDead = true;
	}
}

void EnemyCharacter::UpdateAnimationState()
{
	if (m_hp <= 0) return;

	if (m_animController.GetCurrentState() == EnemyAnimState::Damaged
		&& !m_animController.IsCurrentFinished()) return;

	m_animController.ChangeState( EnemyAnimState::Walk );
}


void EnemyCharacter::Draw( float cameraX, float cameraY ) const
{
	if (m_isDead) return;

	const float drawX = GetXImpl() - cameraX;
	const float drawY = GetYImpl() - cameraY;

	const DrawOrientation orientation
	{
		IsFacingLeftImpl(),
		/*isGravityUp=*/ false
	};

	m_animController.Draw( drawX, drawY, GetDrawWidth(), GetDrawHeight(), orientation );

	if (m_alertTimer > 0 && m_alertImageHandle != -1)
	{
		// びっくりマークをキャラクターの中央上部に表示する。
		constexpr int kAlertOffsetY = 48;
		const int alertX = static_cast< int >( drawX ) + GetDrawWidth() / 2;
		const int alertY = static_cast< int >( drawY ) - kAlertOffsetY;
		DrawGraph( alertX, alertY, m_alertImageHandle, TRUE );
	}

	if constexpr (kIsDebugDraw)
	{
		DrawDebugCollider( cameraX, cameraY );
	}
}

void EnemyCharacter::DrawDebugCollider( float cameraX, float cameraY ) const
{
	const AabbCollider& collider = GetBodyColliderImpl();

	const int left	= static_cast< int >( collider.GetLeft() - cameraX );
	const int top	= static_cast< int >( collider.GetTop() - cameraY );
	const int right = static_cast< int >( collider.GetRight() - cameraX );
	const int bottom = static_cast< int >( collider.GetBottom() - cameraY );

	DrawBox( left, top, right, bottom, GetColor( 255, 0, 0 ), FALSE );
}

EnemyCharacter::PlayerPosition EnemyCharacter::ResolveTargetPlayer(
	const std::vector<PlayerPosition>& players )
{
	if (players.empty()) return PlayerPosition {GetXImpl(), GetYImpl()};

	// 追跡対象が有効なインデックスを指していればそのまま返す。
	if (m_targetPlayerIndex >= 0
		&& m_targetPlayerIndex < static_cast< int >( players.size() ))
	{
		return players[m_targetPlayerIndex];
	}

	// 未追跡時は最近傍プレイヤーを検知範囲内で探して固定する。
	float minDistSq = (std::numeric_limits<float>::max)();
	int   nearestIndex = 0;	// players は空でないので、距離が全て計算できなくても先頭を指す

	for (int i = 0; i < static_cast< int >( players.size() ); ++i)
	{
		const float dx = players[i].x - GetXImpl();
		const float dy = players[i].y - GetYImpl();
		const float distSq = dx * dx + dy * dy;
		if (distSq < minDistSq)
		{
			minDistSq = distSq;
			nearestIndex = i;
		}
	}

	// 検知範囲内に入った時点で追跡対象を固定する。
	const float detectionRangeSq = GetDetectionRange() * GetDetectionRange();
	if (minDistSq <= detectionRangeSq)
	{
		m_targetPlayerIndex = nearestIndex;
		return players[m_targetPlayerIndex];
	}

	// 検知範囲外なら最近傍を返すが固定はしない。
	return players[nearestIndex];
}
