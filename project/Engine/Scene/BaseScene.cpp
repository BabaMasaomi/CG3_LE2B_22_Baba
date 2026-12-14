#include "BaseScene.h"

// タイトルシーンで初期化
// 既存の共有識別値の初期値。最初に生成するシーン自体はGame側で選択する。
int BaseScene::sceneNo_ = TITLE;

// 仮想デストラクタの定義
BaseScene::~BaseScene() {}

// シーン番号のゲッター
int BaseScene::GetSceneNo() { return sceneNo_; }