#pragma once

/// <summary>
/// プレイヤーの入力状態を毎フレーム取得・保持するクラス。
/// </summary>
class InputHandler {
public:
    InputHandler();
    void Update();

    bool IsRightPressed()  const { return m_isRightPressed; }
    bool IsLeftPressed()   const { return m_isLeftPressed; }

    bool IsGravityUpTriggered()   const { return m_isUpPressed && !m_prevUpPressed; }
    bool IsGravityDownTriggered() const { return m_isDownPressed && !m_prevDownPressed; }

	bool IsJumpTriggered() const { return m_isSpacePressed && !m_prevSpacePressed; }

	// キー・マウスのエッジ検出
	bool IsKeyTriggered( int keyCode )   const;
	bool IsMouseTriggered( int mouseButton ) const;

	// 入力を消費済みにする（シーン遷移時の誤検出防止）
	void ConsumeKey( int keyCode );
	void ConsumeMouse( int mouseButton );

	// 対応するキーがなければ '\0' を返す。
	char GetTriggeredChar() const;
private:
	struct KeyCharMap
	{
		int  keyCode;
		char ch;
	};
	static const KeyCharMap kKeyCharTable[];
	static constexpr int kKeyStateSize = 256;

	// マウス入力のエッジ検出用
	int m_prevMouseState = 0;
	int m_currMouseState = 0;

	// 消費済みフラグ
	char m_consumedKeyState[kKeyStateSize] = {};
	int  m_consumedMouseState = 0;

	char m_prevKeyState[kKeyStateSize];
	char m_currKeyState[kKeyStateSize];

	bool m_isRightPressed;
	bool m_isLeftPressed;
	bool m_isUpPressed;
	bool m_isDownPressed;
	bool m_isSpacePressed;

	bool m_prevUpPressed;
	bool m_prevDownPressed;
	bool m_prevSpacePressed;
};
