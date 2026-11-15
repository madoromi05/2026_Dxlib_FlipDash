#include "Camera.h"
#include "Scene/BattleScene/map/Stageinformation.h"
#include <algorithm>

Camera::Camera()
	: m_cameraX(0)
	, m_cameraY(0)
	, m_screenWidth(0)
	, m_screenHeight(0)
{}

Camera::~Camera() {}

void Camera::Initialize(int screenWidth, int screenHeight) {
	m_screenHeight = screenHeight;
	m_screenWidth = screenWidth;
}

void Camera::Update( float targetX, float targetY, const Bounds& mapBounds ) {
	m_cameraX = targetX - m_screenWidth / 2.0f;
	m_cameraY = targetY - m_screenHeight / 2.0f;

	const float wallPx = static_cast< float >( stage_information::kMapGridSize );
	const float minX = static_cast< float >( mapBounds.left ) - wallPx;
	const float minY = static_cast< float >( mapBounds.top ) - wallPx;
	const float maxX = static_cast< float >( mapBounds.right ) - m_screenWidth + wallPx;
	const float maxY = static_cast< float >( mapBounds.bottom ) - m_screenHeight + wallPx;


	m_cameraX = std::max( minX, std::min( m_cameraX, maxX ) );
	m_cameraY = std::max( minY, std::min( m_cameraY, maxY ) );

	//カメラシェイク
	if (m_shakeTimer > 0)
	{
		--m_shakeTimer;
		const float progress = static_cast< float >( m_shakeTimer ) / static_cast< float >( m_shakeDuration );
		const float current = m_shakeIntensity * progress;
		m_shakeOffsetX = current * ( m_shakeTimer % 2 == 0 ? 1.0f : -1.0f );
		m_shakeOffsetY = current * ( m_shakeTimer % 3 == 0 ? 0.5f : -0.5f );
	}
	else
	{
		m_shakeOffsetX = 0.0f;
		m_shakeOffsetY = 0.0f;
	}
}

void Camera::StartShake( float intensity, int durationFrames )
{
	m_shakeIntensity = intensity;
	m_shakeTimer = durationFrames;
	m_shakeDuration = durationFrames;
}
