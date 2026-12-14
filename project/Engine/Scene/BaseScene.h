#pragma once

// シーン名を列挙型で定義
enum SCENE { TITLE, GAME };

// シーン内での処理を行う基底クラス
class BaseScene {
protected:
	// シーン番号を管理する変数
	// 全派生シーンで共有される識別値。現在のSceneManagerはこの値で自動切り替えしない。
	static int sceneNo_;

public:
	// 仮想デストラクタがないと警告される
	// 基底クラスのポインタから削除した際にも、派生シーンのデストラクタを呼ぶ。
	virtual ~BaseScene();

	// 継承先で実装される純粋仮想関数
	// シーン開始時に、そのシーン固有のリソースと状態を準備する。
	virtual void Initialize() = 0;
	// deltaTimeは秒単位。ゲーム全体で計測した経過時間を各シーンへ渡す。
	virtual void Update(float deltaTime) = 0;
	// 描画コマンドを記録する。共通の描画開始・終了は呼び出し側で行う。
	virtual void Draw() = 0;
	// 切り替え・終了前に、シーン固有の再生や保持データを片付ける。
	virtual void Finalize() = 0;

	// ImGuiフレーム内で呼ぶ既定の空処理。デバッグUIが不要なシーンでは実装を省略して良い
	virtual void DrawDebugUI() {}

	// シーン番号のゲッター
	int GetSceneNo();
};