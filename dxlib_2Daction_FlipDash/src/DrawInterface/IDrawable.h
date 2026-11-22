#pragma once

// 描画可能なオブジェクトのインターフェース
class IDrawable
{
public:
    virtual ~IDrawable() = default;

    virtual void Draw(float cameraX, float cameraY) const = 0;
};
