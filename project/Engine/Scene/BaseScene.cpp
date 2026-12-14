#include "BaseScene.h"

// タイトルシーンで初期化
int BaseScene::sceneNo_ = TITLE;

// 仮想デストラクタの定義
BaseScene::~BaseScene() {}

// シーン番号のゲッター
int BaseScene::GetSceneNo() { return sceneNo_; }