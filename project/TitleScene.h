#pragma once
#include "Engine/Scene/BaseScene.h"

// ゲームのタイトルを管理
class TitleScene : public BaseScene {
public:
	// タイトル表示用の状態を準備するための入口。現在は空実装。
	void Initialize()override;
	// 秒単位の経過時間を受け取る更新処理の入口。現在は空実装。
	void Update(float deltaTime) override;
	// タイトル画面を描画するための入口。現在は空実装。
	void Draw()override;
	// タイトルシーン固有の後片付けを行うための入口。現在は空実装。
	void Finalize()override;

private:


};