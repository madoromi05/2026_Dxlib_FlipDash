#pragma once
#include "MapLayers.h"
#include <vector>
#include <memory>
#include "MapGenerator.h"
#include "Camera/Camera.h"
#include "GoalObject.h"
class Map {
public:
    Map();
    ~Map();

    void Initialize(unsigned int seed);
	void Update();
    void Finalize();

    // 壁判定（TileLayerへ委譲）
    bool IsWall(float x, float y);
    void RegisterTo(DrawableList* list);

	int GetStartX() const { return m_generator.GetStartX(); }
	int GetStartY() const { return m_generator.GetStartY(); }
	int GetGoalX()  const { return m_generator.GetGoalX(); }
	int GetGoalY()  const { return m_generator.GetGoalY(); }
	Camera::Bounds GetMapBounds() const {
		const auto b = m_generator.GetMapBounds();
		return Camera::Bounds {b.left, b.top, b.right, b.bottom};
	}
	const std::vector<RoomRect>& GetRooms() const { return m_generator.GetRooms(); }

	const std::vector<std::pair<int, int>>& GetGroundCandidateTiles() const;
	const std::vector<std::pair<int, int>>& GetAirCandidateTiles()    const;

	bool IsPlayerTouchingGoal( const AabbCollider& playerCollider ) const;
	void SetViewportWidth( int w );
private:
	// レイヤーのリスト（親クラスのポインタで管理！）
	// 背景、オブジェクト等は汎用的に管理
	std::vector<std::unique_ptr<MapLayer>> m_layers;

	// 当たり判定用
	TileLayer* m_tileLayer;
	MapGenerator m_generator;
	std::unique_ptr<GoalObject>   m_goalObject;
};
