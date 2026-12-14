#include "SceneManager.h"

// コンストラクタ
SceneManager::SceneManager() {
	// 各シーンの配列
	sceneArr_[TITLE] = std::make_unique<TitleScene>();
	sceneArr_[GAME] = std::make_unique<GameScene>();

	// 初期シーンの設定
	currentSceneNo_ = TITLE;
	prevSceneNo_ = TITLE;
}

// デストラクタ
SceneManager::~SceneManager() {}

// ゲーム全体の処理を一括管理
int SceneManager::Run(const char* keys, const char* preKeys) {

	// シーンのチェック
	prevSceneNo_ = currentSceneNo_;
	currentSceneNo_ = sceneArr_[currentSceneNo_]->GetSceneNo();

	// シーン変更チェック
	if (prevSceneNo_ != currentSceneNo_) {
		sceneArr_[currentSceneNo_]->Initialize();
	}

	// 更新処理
	sceneArr_[currentSceneNo_]->Update();

	// 描画処理
	sceneArr_[currentSceneNo_]->Draw();

	return 0;
}