#pragma once
#include "DxLib.h"
#include "StageInformation.h"
#include "DrawInterface/DrawableList.h"
#include "DrawInterface/IDrawable.h"
#include <vector>
#include <string>

#ifndef TSTRING_DEFINED
#define TSTRING_DEFINED
typedef std::basic_string<TCHAR> tstring;
#endif

struct MapObjectData : public IDrawable {
    int m_x;
    int m_y;
    int m_graphHandle;
    MapObjectData(int posX, int posY, int handle)
        : m_x(posX), m_y(posY), m_graphHandle(handle) {
    }

    void Draw(float cameraX, float cameraY) const override {
        int drawX = m_x - static_cast<int>(cameraX);
        int drawY = m_y - static_cast<int>(cameraY);
        DrawGraph(drawX, drawY, m_graphHandle, TRUE);
    }
};

// 基底クラス
class MapLayer {
public:
    virtual ~MapLayer() = default;
    virtual void Initialize() = 0;
    virtual void Finalize() = 0;
    virtual void RegisterTo(DrawableList* list) = 0;
};

class BackgroundLayer : public MapLayer, public IDrawable {
private:
    int m_graphHandle;
	tstring m_fileName;
public:
    explicit BackgroundLayer(const tstring& fileName) : m_graphHandle(-1), m_fileName(fileName) {}
    void Initialize() override;
    void Finalize() override;
    void RegisterTo(DrawableList* list) override;
    void Draw(float cameraX, float cameraY) const override;
};

class TileLayer : public MapLayer, public IDrawable {
private:
    int m_tileHandles[stage_information::kTileTotalNum]{};                        // 画像ハンドル配列
	int m_mapData[stage_information::kMapHeight][stage_information::kMapWidth];   // マップ配置データ
    int m_collisionTable[stage_information::kTileTotalNum]{};
    bool m_isDebugMode;
	int m_viewportWidth;

public:
    TileLayer();
    void Initialize() override;
    void Finalize() override;
    void RegisterTo(DrawableList* list) override;
    void Draw(float cameraX, float cameraY) const override;
    // 壁判定
    bool IsWall(float x, float y);
	void SetMapData(int mapData[stage_information::kMapHeight][stage_information::kMapWidth], int width, int height);
	void SetViewportWidth( int w ) { m_viewportWidth = w; }
};

