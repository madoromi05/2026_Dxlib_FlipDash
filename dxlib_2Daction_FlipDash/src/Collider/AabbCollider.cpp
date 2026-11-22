#include "AabbCollider.h"
#include "DxLib.h"

AabbCollider::AabbCollider(float width, float height, float offsetX, float offsetY)
    : m_width(width)
    , m_height(height)
    , m_offsetX(offsetX)
    , m_offsetY(offsetY)
{
}

void AabbCollider::SetWorldPosition(float posX, float posY) {
    float actualOffsetX = m_offsetX;
    m_worldMin = Vec2(posX + actualOffsetX, posY + m_offsetY);
    m_worldMax = Vec2(m_worldMin.m_x + m_width, m_worldMin.m_y + m_height);
}

void AabbCollider::GetBoundingBox(Vec2& outMin, Vec2& outMax) const {
    outMin = m_worldMin;
    outMax = m_worldMax;
}

void AabbCollider::DrawDebug(unsigned int color) const {
    DrawBox(
        static_cast<int>(m_worldMin.m_x),
        static_cast<int>(m_worldMin.m_y),
        static_cast<int>(m_worldMax.m_x),
        static_cast<int>(m_worldMax.m_y),
        color, FALSE
    );
}
