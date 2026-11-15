#pragma once

class Camera {
public:
	Camera();
	~Camera();
	struct Bounds { int left, top, right, bottom; };
	void Initialize( int screenWidth, int screenHeight );
	void Update( float targetX, float targetY, const Bounds& bounds );

	float GetX() const { return m_cameraX + m_shakeOffsetX; }
	float GetY() const { return m_cameraY + m_shakeOffsetY; }
	void StartShake( float intensity, int durationFrames );

private:
	float m_cameraX;
	float m_cameraY;
	int m_screenWidth;
	int m_screenHeight;

	static constexpr float kPlayerHitShakeAmplitude = 8.0f;
	static constexpr int   kPlayerHitShakeFrames = 15;

	float m_shakeOffsetX = 0.0f;
	float m_shakeOffsetY = 0.0f;
	float m_shakeIntensity = 0.0f;
	int   m_shakeTimer = 0;
	int   m_shakeDuration = 1;
};
