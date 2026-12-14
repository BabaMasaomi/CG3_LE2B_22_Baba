#pragma once

// シーン名を列挙型で定義
enum SCENE { TITLE, GAME };

// シーン内での処理を行う基底クラス
class BaseScene {
protected:
	// シーン番号を管理する変数
	static int sceneNo_;

public:
	// 継承先で実装される純粋仮想関数
	virtual void Initialize() = 0;
	virtual void Update() = 0;
	virtual void Draw() = 0;
	virtual void Finalize() = 0;

	// 仮想デストラクタがないと警告される
	virtual ~BaseScene();

	// シーン番号のゲッター
	int GetSceneNo();
};