#pragma once
#include "Input/InputHandler.h"
// シーンの種類を定義
enum class SceneType {
	Title,
	Battle,
	MultiMenu,
	GameClear
};

class SceneChanger;
class ScreenSizeManager;
struct NetworkContext;

// シーンのインターフェース
class IScene {
public:
    virtual ~IScene() = default;

    // 初期化
    virtual void Initialize( const NetworkContext& networkContext ) = 0;

    // 更新
	virtual void Update(
		SceneChanger* sceneChanger,
		float                  deltaTime,
		const ScreenSizeManager& screenSizeManager,
		NetworkContext& networkContext,
		InputHandler&
		) = 0;

    // 描画
    virtual void Draw(const ScreenSizeManager& screenSizeManager ) = 0;

    // 終了処理
    virtual void Finalize() = 0;
};
