#pragma once
#include <string>
#include <vector>
#include <tchar.h>

typedef std::basic_string<TCHAR> tstring;

// 一種類のスプライトアニメーションを管理するクラス
// LoadでスプライトシートをDxLib経由で分割読み込みし、
// UpdateとDrawを毎フレーム呼び出すことで再生する。
class SpriteAnimation {
public:
    SpriteAnimation();
    ~SpriteAnimation();

    // スプライトシートを分割して読み込む。
    // 読み込み失敗時はstd::runtime_errorをスローする。
    void Load(const tstring& filePath,
		int totalFrameCount,					// コマの総数
			int splitX, int splitY,				// 分割数
		int frameWidth, int frameHeight );		// コマの幅と高さ

	// isFacingLeft が true の場合、画像を左右反転して描画する。
	void Draw( float x, float y, int drawWidth, int drawHeight,
		bool isFacingLeft = false ) const;

    // DrawModiGraph: 4頂点を指定して自由変形描画
    // (x1,y1)=左上, (x2,y2)=右上, (x3,y3)=右下, (x4,y4)=左下
    void DrawModified(int x1, int y1, int x2, int y2,
        int x3, int y3, int x4, int y4) const;

	void Update();
	void SetAnimSpeed( int speed );
	void SetLoop( bool isLoop );
	void Reset();
	bool IsFinished() const;

private:
	std::vector<int> m_handles;
	int  m_animTimer;
	int  m_currentFrame;
	int  m_animSpeed;
	int  m_frameCount;
	bool m_isLoop;
	bool m_isFinished;
};
