#pragma once

// プレイヤーのHPをハートアイコンで画面左上に表示するUIクラス。
class PlayerHpUI
{
public:
	PlayerHpUI();

	// ハート画像を読み込む。Initialize() で一度だけ呼ぶこと。
	void Initialize();

	// 画面左上に currentHp / maxHp 分のハートを描画する。
	void Draw( int currentHp, int maxHp ) const;

private:
	int m_heartImageHandle; // 満タンハート画像

	static constexpr int kDrawX = 16;
	static constexpr int kDrawY = 16;
	static constexpr int kHeartSize = 32;
	static constexpr int kHeartSpacing = 8;
};
