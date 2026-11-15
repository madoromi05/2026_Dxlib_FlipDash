#include "InputHandler.h"
#include "DxLib.h"

// キーボードで入力する文字テーブル
const InputHandler::KeyCharMap InputHandler::kKeyCharTable[] = {
	{ KEY_INPUT_A, 'A' }, { KEY_INPUT_B, 'B' }, { KEY_INPUT_C, 'C' },
	{ KEY_INPUT_D, 'D' }, { KEY_INPUT_E, 'E' }, { KEY_INPUT_F, 'F' },
	{ KEY_INPUT_G, 'G' }, { KEY_INPUT_H, 'H' }, { KEY_INPUT_I, 'I' },
	{ KEY_INPUT_J, 'J' }, { KEY_INPUT_K, 'K' }, { KEY_INPUT_L, 'L' },
	{ KEY_INPUT_M, 'M' }, { KEY_INPUT_N, 'N' }, { KEY_INPUT_O, 'O' },
	{ KEY_INPUT_P, 'P' }, { KEY_INPUT_Q, 'Q' }, { KEY_INPUT_R, 'R' },
	{ KEY_INPUT_S, 'S' }, { KEY_INPUT_T, 'T' }, { KEY_INPUT_U, 'U' },
	{ KEY_INPUT_V, 'V' }, { KEY_INPUT_W, 'W' }, { KEY_INPUT_X, 'X' },
	{ KEY_INPUT_Y, 'Y' }, { KEY_INPUT_Z, 'Z' },
	{ KEY_INPUT_1, '1' }, { KEY_INPUT_2, '2' }, { KEY_INPUT_3, '3' },
	{ KEY_INPUT_4, '4' }, { KEY_INPUT_5, '5' }, { KEY_INPUT_6, '6' },
	{ KEY_INPUT_7, '7' }, { KEY_INPUT_8, '8' }, { KEY_INPUT_9, '9' },
	{ KEY_INPUT_0, '0' },
	{ 0, '\0' } // 終端
};

InputHandler::InputHandler()
	: m_isRightPressed( false )
	, m_isLeftPressed( false )
	, m_isUpPressed( false )
	, m_isDownPressed( false )
	, m_isSpacePressed( false )
	, m_prevUpPressed( false )
	, m_prevDownPressed( false )
	, m_prevSpacePressed( false )
{
	memset( m_prevKeyState, 0, sizeof( m_prevKeyState ) );
	memset( m_currKeyState, 0, sizeof( m_currKeyState ) );
}

void InputHandler::Update() {
	memcpy( m_prevKeyState, m_currKeyState, sizeof( m_currKeyState ) );
	GetHitKeyStateAll( m_currKeyState );
	m_prevUpPressed = m_isUpPressed;
	m_prevDownPressed = m_isDownPressed;
	m_prevSpacePressed = m_isSpacePressed;

	int key = GetJoypadInputState( DX_INPUT_KEY_PAD1 );

	m_isRightPressed = ( key & PAD_INPUT_RIGHT ) != 0;
	m_isLeftPressed = ( key & PAD_INPUT_LEFT ) != 0;
	m_isUpPressed = ( key & PAD_INPUT_UP ) != 0;
	m_isDownPressed = ( key & PAD_INPUT_DOWN ) != 0;
	m_isSpacePressed = CheckHitKey( KEY_INPUT_SPACE ) != 0;

	// 消費済みフラグをリセット（離されたキーは消費解除）
	for (int i = 0; i < kKeyStateSize; ++i)
	{
		if (m_currKeyState[i] == 0) m_consumedKeyState[i] = 0;
	}

	m_prevMouseState = m_currMouseState;
	m_currMouseState = GetMouseInput();
	// 離されたボタンの消費フラグを解除する。
	{
		int released = m_prevMouseState & ~m_currMouseState;
		m_consumedMouseState &= ~released;
	}
}

char InputHandler::GetTriggeredChar() const
{
	const bool isShift = m_currKeyState[KEY_INPUT_LSHIFT] != 0
		|| m_currKeyState[KEY_INPUT_RSHIFT] != 0;

	for (int i = 0; kKeyCharTable[i].keyCode != 0; ++i)
	{
		const int key = kKeyCharTable[i].keyCode;
		if (m_currKeyState[key] != 0 && m_prevKeyState[key] == 0)
		{
			const char ch = kKeyCharTable[i].ch;
			// 数字はShift状態に関わらずそのまま返す。
			if (ch >= '0' && ch <= '9') return ch;
			return isShift ? ch : static_cast< char >( ch + 32 );
		}
	}
	return '\0';
}

bool InputHandler::IsKeyTriggered( int keyCode ) const
{
	if (m_consumedKeyState[keyCode] != 0) return false;
	return m_currKeyState[keyCode] != 0 && m_prevKeyState[keyCode] == 0;
}

bool InputHandler::IsMouseTriggered( int mouseButton ) const
{
	if (m_consumedMouseState & mouseButton) return false;
	return ( m_currMouseState & mouseButton ) != 0
		&& ( m_prevMouseState & mouseButton ) == 0;
}

void InputHandler::ConsumeKey( int keyCode )
{
	m_consumedKeyState[keyCode] = 1;
}

void InputHandler::ConsumeMouse( int mouseButton )
{
	m_consumedMouseState |= mouseButton;
}
