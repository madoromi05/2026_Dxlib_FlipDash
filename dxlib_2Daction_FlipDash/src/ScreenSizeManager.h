#pragma once

class ScreenSizeManager {
public:
    ScreenSizeManager();
    ~ScreenSizeManager();

	void SetupPreInit();   // DxLib_Init前の設定（グラフモード・ウィンドウ設定）
	bool SetupPostInit();  // DxLib_Init後の設定（仮想スクリーン作成）
    void BeginDraw();
    void EndDraw();
	void ConvertMousePoint( int& mx, int& my ) const;

    int GetLogicalWidth() const { return m_logicalWidth; }
    int GetLogicalHeight() const { return m_logicalHeight; }
private:
    int m_virtualScreenHandle; // 仮想スクリーンのハンドル
    int m_monitorWidth;        // 実際のモニターの幅
    int m_monitorHeight;       // 実際のモニターの高さ
    int m_logicalWidth;        // 横を保存する変数
    int m_logicalHeight;       // 縦を保存する変数
};
