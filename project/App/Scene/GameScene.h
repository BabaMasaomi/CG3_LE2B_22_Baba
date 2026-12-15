#pragma once

#include "Engine/Scene/BaseScene.h"
#include "ParticleSystem.h"
#include "Object3D.h"
#include "Model.h"
#include "Sprite.h"
#include "Audio.h"
#include <string>
#include <vector>

namespace Engine {
	class DirectXCommon;
	class ModelManager;
	class ModelPSO;

	class ParticlePSO;
	class DirectionalLight;
	class Camera;
}

// ゲーム固有のパーティクル表示と、音声・各種パラメーターの確認用UIを担当する。
class GameScene : public BaseScene {
public:
	// Gameが所有する共通機能を借りる。これらの実体はGameSceneより長く保持する。
	GameScene(Engine::DirectXCommon& dxCommon, Engine::ModelManager& modelManager, Engine::ModelPSO& modelPSO, /*Engine::SpritePSO& spritePSO,*/
		Engine::ParticlePSO& particlePSO, Engine::DirectionalLight& directionalLight, Engine::Camera& camera, Engine::Audio& audio);

	void Initialize() override;
	void Update(float deltaTime) override;
	void Draw() override;
	void Finalize() override;

	// ImGuiの編集項目を登録する。ImGuiManagerの初期化や描画命令の実行は行わない。
	void DrawDebugUI() override;

private:
	// 音声選択UIの表示名・読み込み先・再生に使う波形データをまとめる。
	struct SoundEntry {
		// ImGuiの音声一覧に表示する名前。
		std::string displayName;
		// 音声ファイルの読み込み先。相対パスは実行時の作業ディレクトリを基準にする。
		std::string filePath;
		// 再生中にXAudio2から参照されるため、停止するまで波形バッファを保持する。
		Engine::SoundData soundData;
	};

	// Gameが所有する共通機能への非所有ポインタ
	Engine::DirectXCommon* dxCommon_ = nullptr;
	Engine::ModelManager* modelManager_ = nullptr;
	Engine::ModelPSO* modelPSO_ = nullptr;
	Engine::SpritePSO* spritePSO_ = nullptr;
	Engine::ParticlePSO* particlePSO_ = nullptr;
	Engine::DirectionalLight* directionalLight_ = nullptr;
	Engine::Camera* camera_ = nullptr;
	Engine::Audio* audio_ = nullptr;

	/*-------------------- このシーンの固有データ --------------------*/
	// 描画する球
	Engine::Object3D ball_;

	//// このシーンのパーティクル、エミッター設定とInstancing用リソースを保持する。
	//Engine::ParticleSystem particle_;

	// このシーンで選択・再生できる音声の一覧。
	std::vector<SoundEntry> soundEntries_;
	// 音声一覧で現在選択している要素の添字。初期化時に先頭へ戻す。
	int selectedSoundIndex_ = 0;

	// ImGuiの手動生成要求を記録し、次のUpdateで実行する。
	bool emitRequested_ = false;
	// ImGuiの全消去要求を記録し、次のUpdateで実行する。
	bool clearRequested_ = false;
};