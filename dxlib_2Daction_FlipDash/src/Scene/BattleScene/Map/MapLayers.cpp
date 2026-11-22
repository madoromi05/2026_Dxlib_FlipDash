#include "MapLayers.h"
#include "ResourcePath.h"
#include <algorithm>
#include <stdexcept>
#include <cmath>

// =========================================================
// BackgroundLayer の実装
// =========================================================
void BackgroundLayer::Initialize() {
    m_graphHandle = LoadGraph(m_fileName.c_str());

    if (m_graphHandle == -1) {
        throw std::runtime_error("【致命的エラー】背景画像の読み込みに失敗しました。\nパス: ");
    }
}

void BackgroundLayer::Finalize() {
    if (m_graphHandle != -1) DeleteGraph(m_graphHandle);
}

void BackgroundLayer::RegisterTo(DrawableList* list) {
    list->Add(this, stage_information::kZOrderBackground);
}

void BackgroundLayer::Draw(float cameraX, float cameraY) const {
    if (m_graphHandle != -1) {
        int imgWidth, imgHeight;
        GetGraphSize(m_graphHandle, &imgWidth, &imgHeight);
        int targetHeight = stage_information::kStagePixelHeight;
        float scale = (float)targetHeight / imgHeight;
        int drawWidth = (int)(imgWidth * scale);
        int drawHeight = targetHeight;
        float x = -(cameraX * 0.5f);
        float y = -cameraY;
		int drawX = static_cast<int>(x);
		int drawY = static_cast<int>(y);

        DrawExtendGraph(drawX, drawY, drawX + drawWidth, drawHeight + drawY, m_graphHandle, TRUE );
    }
}

// ==========================================
// TileLayer の実装
// ==========================================
TileLayer::TileLayer()
    : m_isDebugMode( false )
	, m_viewportWidth( 1280 )	// 初期値：実際の幅は SetViewportWidth() で上書き
{
    std::fill( std::begin( m_tileHandles ), std::end( m_tileHandles ), -1 );

    // マップデータ定義（枠だけ壁の例）
    for (int y = 0; y < stage_information::kMapHeight; y++) {
        for (int x = 0; x < stage_information::kMapWidth; x++) {
            m_mapData[y][x] = 0;
        }
    }

    // 全部のタイルを「通過可能 (false)」にする
    for (int i = 0; i < stage_information::kTileTotalNum; ++i) {
        m_collisionTable[i] = false;
    }

    // 壁や床にしたいタイルの画像番号をtrueにする
    m_collisionTable[4] = 1;
    m_collisionTable[0] = 1;
    m_collisionTable[41] = 2;
    m_collisionTable[42] = 3;
}

void TileLayer::Initialize() {
    int result = LoadDivGraph(
        ResourcePath::Map::kTileMap, 
        stage_information::kTileTotalNum,
        stage_information::kTileX,
        stage_information::kTileY,
        stage_information::kTileSize,
        stage_information::kTileSize,
        m_tileHandles);

	if (result == -1) {
		throw std::runtime_error("【エラー】タイルマップ画像が見つかりません。");
	}
}

void TileLayer::Finalize() {
    for (auto h : m_tileHandles) {
        if (h != -1) DeleteGraph(h);
    }
}

void TileLayer::RegisterTo(DrawableList* list) {
    list->Add(this, stage_information::kZOrderTile); // タイルは背景より手前なので Zオーダー「10」
}

void TileLayer::Draw( float cameraX, float cameraY ) const {
	const int gs = stage_information::kMapGridSize;

	// カメラ位置からビューポートに映るタイル範囲だけを計算
	const int startX = (std::max)( 0, static_cast< int >( cameraX / gs ) );
	const int endX = (std::min)( stage_information::kMapWidth,
		static_cast< int >( ( cameraX + m_viewportWidth ) / gs ) + 1 );
	const int startY = (std::max)( 0, static_cast< int >( cameraY / gs ) );
	const int endY = (std::min)( stage_information::kMapHeight,
		static_cast< int >( ( cameraY + stage_information::kCameraHeight ) / gs ) + 1 );

	for (int y = startY; y < endY; y++) {
		for (int x = startX; x < endX; x++) {
			int id = m_mapData[y][x];
			if (id >= 0 && m_tileHandles[id] != -1) {
				int drawX = static_cast< int >( x * gs - cameraX );
				int drawY = static_cast< int >( y * gs - cameraY );

				DrawExtendGraph(
					drawX, drawY,
					drawX + gs,
					drawY + gs,
					m_tileHandles[id], TRUE
				);

				if (m_isDebugMode && m_collisionTable[id]) {
					// 当たり判定の枠線（赤色）を描画する
					DrawBox(
						drawX, drawY,
						drawX + gs,
						drawY + gs,
						GetColor( 255, 0, 0 ), FALSE
					);
				}
			}
		}
	}
}

bool TileLayer::IsWall(float x, float y) {
    int xi = static_cast<int>(std::floor(x / static_cast<float>(stage_information::kMapGridSize)));
    int yi = static_cast<int>(std::floor(y / static_cast<float>(stage_information::kMapGridSize)));
    if (xi < 0 || xi >= stage_information::kMapWidth || yi < 0 || yi >= stage_information::kMapHeight) {
        return false;
    }

    int id = m_mapData[yi][xi];

    if (id < 0) {
        return false;
    }

    if (id >= stage_information::kTileTotalNum) {
        return true;
    }

    int type = m_collisionTable[id];

    if (type == 0)return false; //空気
    if (type == 1)return true;  //壁

    int localX = static_cast<int>(x) % stage_information::kMapGridSize;
    int localY = static_cast<int>(y) % stage_information::kMapGridSize;

    if (type == 2) { // 左上がり (◣)
        return localY >= localX;
    }

    if (type == 3) { // 右上がり (◢)
        return localY >= (stage_information::kMapGridSize - 1 - localX);
    }

    return m_collisionTable[id];
}

void TileLayer::SetMapData(int mapData[stage_information::kMapHeight][stage_information::kMapWidth], int width, int height) {
    for (int y = 0; y < height && y < stage_information::kMapHeight; ++y) {
        for (int x = 0; x < width && x < stage_information::kMapWidth; ++x) {
            m_mapData[y][x] = mapData[y][x];
        }
    }
}
