#pragma once
#include "Vecter2.h"

/// <summary>
/// 全コライダーの基底インターフェース
/// </summary>
class ICollider {
public:
    virtual ~ICollider() = default;

    /// <summary>
    /// このコライダーを完全に囲むAABBを返す
    /// outMin に左上、outMax に右下を入れる
    /// </summary>
    virtual void GetBoundingBox(Vec2& outMin, Vec2& outMax) const = 0;

    /// <summary>
    /// デバッグ用当たり判定描画
    /// </summary>
    virtual void DrawDebug(unsigned int color) const = 0;
};
