#include "MapGenerator.h"
#include <algorithm>
#include <stdexcept>
#include <numeric>
#include <set>
#include <unordered_set>

using CellType = map_generation::CellType;

namespace {
	// 敵の体サイズ（スポーン候補フィルタリング用）
	constexpr int kEnemyBodyHalfWidthTiles = 1;
	constexpr int kEnemyBodyHeightTiles = 2;

	// std::shuffle は uniform_int_distribution を内部使用するため
	// MSVCのマイナーバージョン差で同じseedでも異なる順序になる。
	// gen() を直接使う Fisher-Yates に置き換えて完全に決定論的にする。
	template<typename T>
	void shuffleDeterministic( std::vector<T>& v, std::mt19937& gen )
	{
		for (int i = static_cast<int>( v.size() ) - 1; i > 0; --i)
		{
			const int j = static_cast<int>(
				gen() % static_cast<unsigned>( i + 1 ) );
			std::swap( v[i], v[j] );
		}
	}
}

MapGenerator::MapGenerator()
	: m_width( 0 ), m_height( 0 )
	, m_startX( 0 ), m_startY( 0 )
	, m_goalX( 0 ), m_goalY( 0 )
{}

// -------------------------------------------------------
// 外部公開：マップ生成エントリーポイント
// -------------------------------------------------------
void MapGenerator::Generate(
	int outMapData[][stage_information::kMapWidth],
	int width,
	int height,
	unsigned int seed )
{
	m_width = width;
	m_height = height;

	std::mt19937 gen( seed );

	// バックトラッキングで一本道グリッド経路を生成する（左右対称を除外）
	std::vector<int>  path;
	std::vector<bool> visited(
		stage_information::kRoomGridCols * stage_information::kRoomGridRows,
		false
	);

	for (;;)
	{
		path.clear();
		std::fill( visited.begin(), visited.end(), false );
		if (!Backtrack( path, visited, gen ))
		{
			throw std::runtime_error( "【致命的エラー】マップ経路の生成に失敗しました。" );
		}
		if (!IsPathLeftRightSymmetric( path )) break;
	}

	// スタート・ゴールのタイル座標（各区画の中央）を記録する
	const int startIdx = path.front();
	const int goalIdx = path.back();

	m_startX = CellCol( startIdx ) * stage_information::kRoomSize + stage_information::kRoomSize / 2;
	m_startY = CellRow( startIdx ) * stage_information::kRoomSize + stage_information::kRoomSize / 2;
	m_goalX = CellCol( goalIdx ) * stage_information::kRoomSize + stage_information::kRoomSize / 2;
	m_goalY = CellRow( goalIdx ) * stage_information::kRoomSize + stage_information::kRoomSize / 2;

	WriteToMapData( outMapData, path );

	// 使用グリッドのピクセル範囲を計算する
	int minCol = stage_information::kRoomGridCols, minRow = stage_information::kRoomGridRows;
	int maxCol = 0, maxRow = 0;
	for (const int idx : path) {
		const int col = CellCol( idx );
		const int row = CellRow( idx );
		minCol = std::min( minCol, col );
		minRow = std::min( minRow, row );
		maxCol = std::max( maxCol, col );
		maxRow = std::max( maxRow, row );
	}
	const int pixelPerTile = stage_information::kMapGridSize;
	const int roomPx = stage_information::kRoomSize * pixelPerTile;
	m_mapBounds.left = minCol * roomPx + pixelPerTile;
	m_mapBounds.top = minRow * roomPx + pixelPerTile;
	m_mapBounds.right = ( maxCol + 1 ) * roomPx - pixelPerTile;
	m_mapBounds.bottom = ( maxRow + 1 ) * roomPx - pixelPerTile;

	// RoomRect はスタート区画のみ登録する（Mapクラスからスポーン位置として参照される）
	m_rooms.clear();
	RoomRect startRoom {
		CellCol( startIdx ) * stage_information::kRoomSize,
		CellRow( startIdx ) * stage_information::kRoomSize,
		stage_information::kRoomSize,
		stage_information::kRoomSize
	};
	m_rooms.push_back( startRoom );

	BuildSpawnCandidates();
}

// -------------------------------------------------------
// グリッドセルの隣接セルリストを返す
// -------------------------------------------------------
std::vector<int> MapGenerator::GetGridNeighbors( int idx ) const {
	const int col = CellCol( idx );
	const int row = CellRow( idx );

	std::vector<int> result;
	result.reserve( 4 );

	const int dCol[] = {0,  0, -1, 1};
	const int dRow[] = {-1,  1,  0, 0};

	for (int d = 0; d < 4; ++d) {
		const int nc = col + dCol[d];
		const int nr = row + dRow[d];
		if (nc >= 0 && nc < stage_information::kRoomGridCols &&
			nr >= 0 && nr < stage_information::kRoomGridRows) {
			result.push_back( CellIndex( nc, nr ) );
		}
	}
	return result;
}

// -------------------------------------------------------
// next への移動が接続数制約を満たすか検証する。
// 空間的に隣接する訪問済みセルのうち、直前セル prev 以外が
// 存在する場合は接続数が 2 を超えるためNG。
// -------------------------------------------------------
bool MapGenerator::CanVisit( int next, int prev, const std::vector<bool>& visited ) const {
	for (const int nb : GetGridNeighbors( next )) {
		if (nb == prev) continue;
		if (visited[nb]) return false;
	}
	return true;
}

// -------------------------------------------------------
// バックトラッキングで一本道グリッド経路を生成する。
// kRoomGridCount 個のセルが一本道になるまで再帰する。
// -------------------------------------------------------
bool MapGenerator::Backtrack(
	std::vector<int>& path,
	std::vector<bool>& visited,
	std::mt19937& gen )
{
	// 経路が目標長に達したら成功
	if (static_cast< int >( path.size() ) == stage_information::kRoomGridCount) {
		return true;
	}

	const int total = stage_information::kRoomGridCols * stage_information::kRoomGridRows;

	// 最初の1手はランダムなスタートセルを選ぶ
	if (path.empty()) {
		std::vector<int> starts( total );
		std::iota( starts.begin(), starts.end(), 0 );
		shuffleDeterministic( starts, gen );

		for (const int startCell : starts) {
			path.push_back( startCell );
			visited[startCell] = true;

			// スタート区画の真下を経路に使わせない
			const int belowCell = CellIndex( CellCol( startCell ), CellRow( startCell ) + 1 );
			const bool hasBelowCell = CellRow( startCell ) + 1 < stage_information::kRoomGridRows;
			if (hasBelowCell) visited[belowCell] = true;

			if (Backtrack( path, visited, gen )) return true;

			path.pop_back();
			visited[startCell] = false;
			if (hasBelowCell) visited[belowCell] = false;
		}
		return false;
	}

	// 現在地の隣接セルをシャッフルして順に試す
	const int cur = path.back();
	const int prev = path.size() >= 2 ? path[path.size() - 2] : -1;

	std::vector<int> candidates = GetGridNeighbors( cur );
	shuffleDeterministic( candidates, gen );

	for (const int next : candidates) {
		if (visited[next]) continue;
		if (!CanVisit( next, cur, visited )) continue;

		// ゴール候補（最後のセル）は端点制約（接続数=1）を追加検証する
		const bool isLastCell =
			static_cast< int >( path.size() ) + 1 == stage_information::kRoomGridCount;
		if (isLastCell) {
			// next の隣接セルのうち cur 以外に訪問済みがあれば接続数 ≥ 2 になるためNG
			bool hasOtherVisitedNeighbor = false;
			for (const int nb : GetGridNeighbors( next )) {
				if (nb != cur && visited[nb]) {
					hasOtherVisitedNeighbor = true;
					break;
				}
			}
			if (hasOtherVisitedNeighbor) continue;
		}

		path.push_back( next );
		visited[next] = true;

		if (Backtrack( path, visited, gen )) return true;

		// バックトラック
		path.pop_back();
		visited[next] = false;
	}

	return false;
}

// -------------------------------------------------------
// グリッド経路をタイルマップに変換して書き出す。
// 選択された区画は全マスを Empty、それ以外は Wall にする。
// -------------------------------------------------------
void MapGenerator::WriteToMapData(
	int outMapData[][stage_information::kMapWidth],
	const std::vector<int>& path )
{
	constexpr int kWallTileId = 0;
	constexpr int kEmptyTileId = -1;

	// まず全マスを壁で埋める
	for (int y = 0; y < m_height; ++y) {
		for (int x = 0; x < m_width; ++x) {
			outMapData[y][x] = kWallTileId;
		}
	}

	// m_grid も壁で初期化する（BuildSpawnCandidates が参照する）
	m_grid.assign(
		static_cast< size_t >( m_width ),
		std::vector<CellType>( static_cast< size_t >( m_height ), CellType::Wall )
	);
	// 経路上の各区画を空間にする
	const std::set<int> pathSet( path.begin(), path.end() );

	for (const int idx : path) {
		const int col = CellCol( idx );
		const int row = CellRow( idx );
		const int originX = col * stage_information::kRoomSize;
		const int originY = row * stage_information::kRoomSize;

		// 隣接する選択済み区画の方向を調べる
		const bool openTop = pathSet.count( CellIndex( col, row - 1 ) ) > 0;
		const bool openBottom = pathSet.count( CellIndex( col, row + 1 ) ) > 0;
		const bool openLeft = pathSet.count( CellIndex( col - 1, row ) ) > 0;
		const bool openRight = pathSet.count( CellIndex( col + 1, row ) ) > 0;

		for (int dy = 0; dy < stage_information::kRoomSize; ++dy) {
			for (int dx = 0; dx < stage_information::kRoomSize; ++dx) {
				const int tx = originX + dx;
				const int ty = originY + dy;
				outMapData[ty][tx] = kEmptyTileId;
				m_grid[tx][ty] = CellType::Empty;
			}
		}
	}
	for (int x = 0; x < stage_information::kMapWidth; ++x) {
		outMapData[0][x] = kWallTileId;
		outMapData[stage_information::kMapHeight - 1][x] = kWallTileId;
		m_grid[x][0] = CellType::Wall;
		m_grid[x][stage_information::kMapHeight - 1] = CellType::Wall;
	}
	for (int y = 0; y < stage_information::kMapHeight; ++y) {
		outMapData[y][0] = kWallTileId;
		outMapData[y][stage_information::kMapWidth - 1] = kWallTileId;
		m_grid[0][y] = CellType::Wall;
		m_grid[stage_information::kMapWidth - 1][y] = CellType::Wall;
	}
}

// -------------------------------------------------------
// マップ範囲外か判定する
// -------------------------------------------------------
bool MapGenerator::IsOutOfBounds( int x, int y ) const {
	return x < 0 || x >= m_width || y < 0 || y >= m_height;
}

// -------------------------------------------------------
// 生成したパスが左右対称か判定する。
// すべてのセル (col, row) に対して鏡像 (kRoomGridCols-1-col, row) も
// パスに含まれるなら左右対称とみなす。
// -------------------------------------------------------
bool MapGenerator::IsPathLeftRightSymmetric( const std::vector<int>& path ) const {
	std::unordered_set<int> pathSet( path.begin(), path.end() );
	for (int idx : path)
	{
		int col = CellCol( idx );
		int row = CellRow( idx );
		int mirrorIdx = CellIndex( stage_information::kRoomGridCols - 1 - col, row );
		if (!pathSet.count( mirrorIdx )) return false;
	}
	return true;
}

// -------------------------------------------------------
// 地上・空中の敵スポーン候補タイルを構築する。
// スタート地点から kEnemySpawnMinRadius 以内は除外する。
// -------------------------------------------------------
void MapGenerator::BuildSpawnCandidates() {
	m_groundCandidateTiles.clear();
	m_airCandidateTiles.clear();

	for (int y = 1; y < m_height - 1; ++y) {
		for (int x = 1; x < m_width - 1; ++x) {
			if (m_grid[x][y] != CellType::Empty) continue;

			// スタート地点から近すぎる位置は除外する
			const int deltaX = x - m_startX;
			const int deltaY = y - m_startY;
			if (deltaX * deltaX + deltaY * deltaY
				<= kEnemySpawnMinRadius * kEnemySpawnMinRadius) continue;

			// 敵の横幅分の空間があるか確認する
			bool isSideBlocked = false;
			for (int dx = -kEnemyBodyHalfWidthTiles; dx <= kEnemyBodyHalfWidthTiles; ++dx) {
				if (IsOutOfBounds( x + dx, y ) || m_grid[x + dx][y] == CellType::Wall) {
					isSideBlocked = true;
					break;
				}
			}
			if (isSideBlocked) continue;

			// 敵の身長分の空間があるか確認する
			bool isTopBlocked = false;
			for (int dy = 1; dy <= kEnemyBodyHeightTiles; ++dy) {
				if (IsOutOfBounds( x, y - dy ) || m_grid[x][y - dy] == CellType::Wall) {
					isTopBlocked = true;
					break;
				}
			}
			if (isTopBlocked) continue;

			// 空中候補：左右・上方向の条件を満たすすべての Empty マス
			m_airCandidateTiles.push_back( {x, y} );

			// 地上候補：さらに真下が壁であるマスのみ
			if (!IsOutOfBounds( x, y + 1 ) && m_grid[x][y + 1] == CellType::Wall) {
				m_groundCandidateTiles.push_back( {x, y} );
			}
		}
	}
}
