#include "Map.h"
#include "ResourcePath.h"

Map::Map() : m_tileLayer(nullptr) {}

Map::~Map() {
    Finalize();
}

void Map::Initialize(unsigned int seed) {
    // 遠景レイヤー生成
    m_layers.push_back(std::make_unique<BackgroundLayer>(ResourcePath::Map::kBackground));

    // タイルレイヤー生成
    auto tileLayer = std::make_unique<TileLayer>();
    m_tileLayer = tileLayer.get();
    m_layers.push_back(std::move(tileLayer));

	// オブジェクトレイヤー生成
	// m_layers.push_back(std::make_unique<ObjectLayer>());

	// 全レイヤー初期化
	for (auto& layer : m_layers) {
		layer->Initialize();
	}

	int tempMapData[stage_information::kMapHeight][stage_information::kMapWidth];

	// マップ自動生成を実行
	m_generator.Generate(
		tempMapData,
		stage_information::kMapWidth,
		stage_information::kMapHeight,
		seed
	);

	// seedから同じ乱数エンジンを再構築して敵配置座標を生成
	std::mt19937 gen( seed );
	// 生成されたデータを TileLayer にセット
	m_tileLayer->SetMapData(
		tempMapData,
		stage_information::kMapWidth,
		stage_information::kMapHeight
	);
	// ゴールオブジェクト生成・初期化
	m_goalObject = std::make_unique<GoalObject>(
		m_generator.GetGoalX(),
		m_generator.GetGoalY()
	);
	m_goalObject->Initialize();
}

void Map::Update() {
	if (m_goalObject) {
		m_goalObject->Update();
	}
}

bool Map::IsWall(float x, float y) {
    if (m_tileLayer) {
        return m_tileLayer->IsWall(x, y);
    }
    return false;
}

void Map::Finalize() {
	if (m_goalObject) {
		m_goalObject->Finalize();
		m_goalObject.reset();
	}
	for (auto& layer : m_layers) {
		layer->Finalize();
	}
	m_layers.clear();
	m_tileLayer = nullptr;
}

void Map::RegisterTo( DrawableList* list ) {
	for (auto& layer : m_layers) {
		layer->RegisterTo( list );
	}
	if (m_goalObject) {
		list->Add( m_goalObject.get(), stage_information::kZOrderObjectBase );
	}
}

const std::vector<std::pair<int, int>>& Map::GetGroundCandidateTiles() const
{
	return m_generator.GetGroundCandidateTiles();
}

const std::vector<std::pair<int, int>>& Map::GetAirCandidateTiles() const
{
	return m_generator.GetAirCandidateTiles();
}

void Map::SetViewportWidth( int w ) {
	if (m_tileLayer) {
		m_tileLayer->SetViewportWidth( w );
	}
}

bool Map::IsPlayerTouchingGoal( const AabbCollider& playerCollider ) const {
	if (m_goalObject) {
		return m_goalObject->IsPlayerTouching( playerCollider );
	}
	return false;
}
