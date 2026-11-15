#include "StompHandler.h"
#include "DxLib.h"
#include "SoundPath.h"

StompHandler::StompHandler()
{
	m_seStompHandle = LoadSoundMem( SoundPath::SE::kStomp );
	if (m_seStompHandle != -1) ChangeVolumeSoundMem( SoundPath::Volume::kSE, m_seStompHandle );
}

StompHandler::~StompHandler()
{
	if (m_seStompHandle != -1)
		DeleteSoundMem( m_seStompHandle );
}

StompHandler::HitStompResult StompHandler::Update(
	PlayerCharacter& player,
	std::vector<std::unique_ptr<EnemyCharacter>>& enemies,
	NetworkClient* client )
{
	HitStompResult result;
	if (player.IsDead()) return result;

	const AabbCollider& playerCollider = player.GetMovement().GetBodyCollider();
	Vec2 playerMin, playerMax;
	playerCollider.GetBoundingBox( playerMin, playerMax );

	const bool isFalling = player.GetMovement().IsFallingInGravityDirection();

	const float playerCx = ( playerMin.m_x + playerMax.m_x ) * 0.5f;
	const float playerCy = ( playerMin.m_y + playerMax.m_y ) * 0.5f;

	// 画面に映る範囲を超えた敵は衝突し得ないため早期スキップ
	constexpr float kCullRange = 1000.0f;

	for (auto& enemy : enemies)
	{
		if (enemy->IsDead()) continue;

		const AabbCollider& enemyCollider = enemy->GetBodyCollider();
		Vec2 enemyMin, enemyMax;
		enemyCollider.GetBoundingBox( enemyMin, enemyMax );

		// 粗い距離チェック：中心が kCullRange より遠ければ AABB 判定をスキップ
		const float ecx = ( enemyMin.m_x + enemyMax.m_x ) * 0.5f;
		const float ecy = ( enemyMin.m_y + enemyMax.m_y ) * 0.5f;
		if (std::abs( ecx - playerCx ) > kCullRange || std::abs( ecy - playerCy ) > kCullRange) continue;

		const bool overlapsX = playerMax.m_x > enemyMin.m_x && playerMin.m_x < enemyMax.m_x;
		const bool overlapsY = playerMax.m_y > enemyMin.m_y && playerMin.m_y < enemyMax.m_y;
		if (!overlapsX || !overlapsY) continue;

		const float enemyCenterY = ( enemyMin.m_y + enemyMax.m_y ) * 0.5f;
		const bool isRising = !player.GetMovement().IsGrounded()
			&& !player.GetMovement().IsFallingInGravityDirection();

		// 重力関係なく落下中に踏みつけ
		const bool isStomp = isFalling;
		if (isStomp)
		{
			const int damage = player.OnStompEnemy();
			if (m_seStompHandle != -1)
				PlaySoundMem( m_seStompHandle, DX_PLAYTYPE_BACK, TRUE );

			// マルチ時はサーバーへ通知し、シングル時はローカルへ直接適用する。
			if (client != nullptr)
			{
				client->SendEnemyDamage( enemy->GetEnemyId(), damage );
				enemy->TakeDamage( damage );
			}
			else
			{
				enemy->TakeDamage( damage );
			}
			result.hitOccurred = true;
		}
		else if (!player.IsInvincible())
		{
			// ゲームオーバーを通知する。
			const float knockbackDirX = ( playerCx >= ecx ) ? 1.0f : -1.0f;

			if (player.TakeDamage( 1, knockbackDirX ))
				result.gameOver = true;
			result.hitOccurred = true;
			result.playerDamaged = true;
		}
	}
	return result;
}
