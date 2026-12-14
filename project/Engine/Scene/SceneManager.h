#pragma once
#include <memory>
#include "BaseScene.h"
#include "TitleScene.h"
#include "GameScene.h"

class SceneManager {
private:
	// シーンを保持するメンバ変数
	std::unique_ptr<BaseScene> sceneArr_[3];

	// どのシーンを呼び出すか管理する変数
	int currentSceneNo_;
	int prevSceneNo_;

public:
	SceneManager();
	~SceneManager();

	// ゲーム全体の処理を一括管理
	int Run(const char* keys, const char* preKeys);
};