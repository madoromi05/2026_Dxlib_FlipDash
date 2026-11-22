#pragma once

/// <summary>
/// 2Dベクトル構造体
/// コライダーの位置・範囲の受け渡しと四則演算を提供する
/// </summary>
struct Vec2 {
    float m_x;
    float m_y;

    Vec2() : m_x(0.0f), m_y(0.0f) {}
    Vec2(float x, float y) : m_x(x), m_y(y) {}

    // 四則演算
    Vec2 operator+(const Vec2& other) const { return Vec2(m_x + other.m_x, m_y + other.m_y); }
    Vec2 operator-(const Vec2& other) const { return Vec2(m_x - other.m_x, m_y - other.m_y); }
    Vec2 operator*(float scalar) const { return Vec2(m_x * scalar, m_y * scalar); }
    Vec2 operator/(float scalar) const { return Vec2(m_x / scalar, m_y / scalar); }

    Vec2& operator+=(const Vec2& other) { m_x += other.m_x; m_y += other.m_y; return *this; }
    Vec2& operator-=(const Vec2& other) { m_x -= other.m_x; m_y -= other.m_y; return *this; }

    Vec2 operator-() const { return Vec2(-m_x, -m_y); }
};
