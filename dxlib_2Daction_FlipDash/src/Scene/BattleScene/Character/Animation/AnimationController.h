#pragma once
#include "SpriteAnimation.h"
#include <array>

// アニメーションの1ステートに必要な設定値をまとめた構造体。
// PlayerやEnemyなどキャラクターごとの差異をこの構造体で表現し、
// AnimationController::Initialize() に注入することで
// コントローラー自身をキャラクター非依存に保つ。
struct AnimationConfig
{
	tstring resourcePath = _T( "" );
	int         totalFrames = 0;
	int         columns = 0;
	int         rows = 0;
	int         frameWidth = 0;
	int         frameHeight = 0;
	int         animSpeed = 8;
	bool        isLoop = true;
};

// 描画時のキャラクターの向きと重力方向を表す構造体。
// bool を2つ並べると引数の順序ミスが起きやすいため、専用の構造体にまとめる。
struct DrawOrientation
{
	bool isFacingLeft = false;
	bool isGravityUp = false;
};

// キャラクターのステートマシンとアニメーション再生を管理するクラス。
// リソースパスや再生設定は AnimationConfig として外部から注入するため、
// Player・Enemy など異なるキャラクターで共通して使用できる。
// 使い方: Initialize() でステートごとの Config を渡し、
//         毎フレーム Update() → Draw() を呼ぶ。

// テンプレート引数 TState にキャラクターごとのAnimState enum class を渡す
template <typename TState>
class AnimationController
{
public:
	static constexpr int kStateCount = static_cast< int >( TState::Count );

	AnimationController()
		: m_currentAnimation( nullptr )
		, m_currentState( static_cast< TState >( 0 ) )
	{}

	// ステートごとのアニメーション設定を受け取り初期化する。
	// configs の要素数は kStateCount と一致している必要がある。
	void Initialize( const std::array<AnimationConfig, kStateCount>& configs )
	{
		for (int i = 0; i < kStateCount; ++i)
		{
			const AnimationConfig& config = configs[i];
			m_animations[i].Load(
				config.resourcePath,
				config.totalFrames, config.columns, config.rows,
				config.frameWidth, config.frameHeight );
			m_animations[i].SetAnimSpeed( config.animSpeed );
			m_animations[i].SetLoop( config.isLoop );
		}
		m_currentAnimation = &m_animations[0];
		m_currentState = static_cast< TState >( 0 );
	}

	void Update()
	{
		if (m_currentAnimation != nullptr)
		{
			m_currentAnimation->Update();
		}
	}

	// orientation に応じて左右・上下を反転して描画する。
	void Draw( float x, float y, int drawWidth, int drawHeight,
		const DrawOrientation& orientation ) const
	{
		if (m_currentAnimation == nullptr) return;

		const int  leftX = static_cast< int >( x );
		const int  topY = static_cast< int >( y );
		const int  rightX = leftX + drawWidth;
		const int  bottomY = topY + drawHeight;
		const bool needsFlip = orientation.isFacingLeft || orientation.isGravityUp;

		if (!needsFlip)
		{
			m_currentAnimation->Draw( x, y, drawWidth, drawHeight, false );
			return;
		}

		const DrawVertices v = CalcDrawVertices( leftX, rightX, topY, bottomY, orientation );
		m_currentAnimation->DrawModified(
			v.lx, v.ty,
			v.rx, v.ty,
			v.rx, v.by,
			v.lx, v.by );
	}

	// 同じ状態への遷移要求は無視する。
	void ChangeState( TState newState )
	{
		if (m_currentState == newState) return;
		m_currentState = newState;
		m_currentAnimation = &m_animations[static_cast< int >( newState )];
		m_currentAnimation->Reset();
	}

	bool IsCurrentFinished() const
	{
		if (m_currentAnimation == nullptr) return false;
		return m_currentAnimation->IsFinished();
	}

	TState GetCurrentState() const { return m_currentState; }

private:
	struct DrawVertices
	{
		int lx, rx, ty, by;
	};

	// 左右・上下の反転フラグから DrawModified に渡す4頂点座標を計算する。
	// 左右反転はX座標の入れ替え、上下反転はY座標の入れ替えで独立して処理できる。
	static DrawVertices CalcDrawVertices( int leftX, int rightX, int topY, int bottomY,
		const DrawOrientation& orientation )
	{
		return DrawVertices {
			orientation.isFacingLeft ? rightX : leftX,
			orientation.isFacingLeft ? leftX : rightX,
			orientation.isGravityUp ? bottomY : topY,
			orientation.isGravityUp ? topY : bottomY
		};
	}

	std::array<SpriteAnimation, kStateCount> m_animations;
	SpriteAnimation* m_currentAnimation;
	TState           m_currentState;
};
