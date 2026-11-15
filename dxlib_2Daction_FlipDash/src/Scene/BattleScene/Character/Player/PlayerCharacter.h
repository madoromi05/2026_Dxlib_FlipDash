#pragma once
#include "DrawInterface/IDrawable.h"
#include "Input/InputHandler.h"
#include "PlayerMovementController.h"
#include "PlayerAnimationComponent.h"
#include "PlayerHpUI.h"

class Map;

// プレイヤーキャラクター。入力受付・物理演算・アニメーションを統括する。
// 重力方向を上下に切り替える機能を持つ。
// 操作:
//   左右キー     : 水平移動
//   上キー       : 重力を上向きに切り替え（天井に落下）
//   下キー       : 重力を下向きに切り替え（床に落下）
class PlayerCharacter : public IDrawable {
public:
    PlayerCharacter();
    ~PlayerCharacter();
    void Initialize(Map* map);
    void Update(class Map* map, float deltaTime );
    void Draw(float cameraX, float cameraY) const override;

    int GetX() const { return static_cast<int>(m_movement.GetX()); }
    int GetY() const { return static_cast<int>(m_movement.GetY()); }

	// ダメージを与える。無敵中・リスポーン中は無視する。
	bool TakeDamage( int damage = 1, float knockbackDirX = 0.0f );
	bool IsDamaged() const { return m_damagedTimer > 0; }
	// HP が 0 になった後、リスポーン待機中は true を返す。
	bool IsRespawning() const { return m_respawnTimer > 0; }
	// 点滅アニメーション中に非表示フレームであれば true を返す（Draw で使用）。
	bool IsBlinkHidden() const;
	void UpdateRespawn();
	void SetGoalReached() { m_isGoalReached = true; }
	bool IsGoalReached()  const { return m_isGoalReached; }
	// リスポーン待機中は死亡扱いにしないため、IsRespawning() も確認する。
	bool IsDead()       const { return m_hp <= 0 && !IsRespawning(); }
	bool IsInvincible() const { return m_invincibleTimer > 0; }
	int  GetHp()        const { return m_hp; }
	int  GetMaxHp()     const { return kMaxHp; }
	PlayerMovementController& GetMovement() { return m_movement; }
    const PlayerMovementController& GetMovement() const { return m_movement; }

	int OnStompEnemy();
	bool IsBouncing() const { return m_isBouncing; }

private:
    void HandleGravityInput();

    InputHandler m_input;
	PlayerMovementController m_movement;
	PlayerAnimationComponent m_animComponent;

    bool m_isDebugMode;
    bool m_isBouncing;
	
	int m_stompCombo;	// 連続で敵を踏んだ回数。着地時にリセットする。
	int m_hp;
	int m_invincibleTimer;
	int m_respawnTimer;
	int m_blinkCounter;
	int m_damagedTimer = 0;
	bool m_isGoalReached;
	PlayerHpUI m_hpUI;

	Map* m_map = nullptr;

	int m_seJumpHandle   = -1;
	int m_seDamageHandle = -1;

	static constexpr int kDamagedFrames = 20;

    static constexpr int kDrawWidth = 128;
    static constexpr int kDrawHeight = 128;

	static constexpr int kInvincibleFrames = 60;
	static constexpr int kMaxHp = 5;
	static constexpr int kRespawnFrames = 30;
	static constexpr int kBlinkInterval = 6;

	// 描画原点とコライダー原点のオフセット。重力上向き時の描画補正に使用する。
	static constexpr float  kColliderOffsetY = 40.0f;
	static constexpr float  kColliderHeight = 90.0f;
};
