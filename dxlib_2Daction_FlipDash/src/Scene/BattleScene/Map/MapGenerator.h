#pragma once
#include <vector>
#include <random>
#include "StageInformation.h"

// バックトラッキング法による一本道区画生成クラス。
// 5×5のグリッド上で kRoomGridCount 個の区画を一本道に並べ、
// 各区画を 20×20 マスの空間としてマップデータに書き出す。
// 隣接区画は壁なしで直接つながり、中間区画の空間的接続数 ≤ 2、
// 両端（スタート・ゴール）の接続数 = 1 が保証される。

namespace map_generation {

	enum class CellType {
		Empty = 0,
		Wall = 1,
	};

}

struct RoomRect {
	int x, y, w, h;
};

class MapGenerator {
public:
	MapGenerator();

	// マップを生成して outMapData に書き込む。
	// outMapData のサイズは [kMapHeight][kMapWidth] であること。
	void Generate(
		int outMapData[][stage_information::kMapWidth],
		int width,
		int height,
		unsigned int seed
	);

	// タイル座標（区画中央）
	int GetStartX() const { return m_startX; }
	int GetStartY() const { return m_startY; }

	int GetGoalX()  const { return m_goalX; }
	int GetGoalY()  const { return m_goalY; }
	// 使用グリッドのピクセル単位の外接矩形を返す
	struct MapBounds { int left, top, right, bottom; };
	MapBounds GetMapBounds() const { return m_mapBounds; }

	const std::vector<RoomRect>& GetRooms()               const { return m_rooms; }
	const std::vector<std::pair<int, int>>& GetGroundCandidateTiles() const { return m_groundCandidateTiles; }
	const std::vector<std::pair<int, int>>& GetAirCandidateTiles()    const { return m_airCandidateTiles; }

private:
	// -------------------------------------------------------
	// グリッド探索（バックトラッキング）
	// -------------------------------------------------------

	// 5×5グリッドのセルインデックス ↔ 座標変換
	static int  CellIndex( int col, int row ) { return row * stage_information::kRoomGridCols + col; }
	static int  CellCol( int idx ) { return idx % stage_information::kRoomGridCols; }
	static int  CellRow( int idx ) { return idx / stage_information::kRoomGridCols; }

	// idx の上下左右に隣接するグリッドセルを返す
	static std::vector<int> GetGridNeighbors( int idx );

	// next へ進んだとき接続数制約を満たすか検証する。
	// visited には現在経路上のセルが入っている。
	// prev は直前のセル（next と経路上でつながるセル）。
	static bool CanVisit( int next, int prev, const std::vector<bool>& visited );

	// バックトラッキングで一本道グリッド経路を生成する。
	// 成功時は true を返し path に結果を格納する。
	static bool Backtrack(
		std::vector<int>& path,
		std::vector<bool>& visited,
		std::mt19937& gen
	);

	// -------------------------------------------------------
	// マップデータ書き出し
	// -------------------------------------------------------

	// グリッド経路をタイルマップ（wall/empty）に変換して書き出す。
	// m_grid も同時に更新するため非 const。
	void WriteToMapData(
		int outMapData[][stage_information::kMapWidth],
		const std::vector<int>& path
	);

	// 敵スポーン候補タイルを構築する
	void BuildSpawnCandidates();

	// マップ範囲外か判定する
	bool IsOutOfBounds( int x, int y ) const;

	// 生成したパスが左右対称か判定する（対称なら再生成が必要）
	static bool IsPathLeftRightSymmetric( const std::vector<int>& path );

	// -------------------------------------------------------
	// メンバ変数
	// -------------------------------------------------------
	int m_width;
	int m_height;
	int m_startX;   // スタート区画中央のタイルX座標
	int m_startY;   // スタート区画中央のタイルY座標
	int m_goalX;    // ゴール区画中央のタイルX座標
	int m_goalY;    // ゴール区画中央のタイルY座標

	std::vector<RoomRect>           m_rooms;
	std::vector<std::pair<int, int>> m_groundCandidateTiles;
	std::vector<std::pair<int, int>> m_airCandidateTiles;

	// タイル単位のマップデータ（壁判定・スポーン候補構築に使用）
	using Grid = std::vector<std::vector<map_generation::CellType>>;
	Grid m_grid;

	// スタートから一定距離内に敵を生成しないための半径
	static constexpr int kEnemySpawnMinRadius = 5;
	MapBounds m_mapBounds {};
};
