#include "GameScene.h"

#include "Engine/Base/DirectXCommon.h"
#include "Engine/Resource/ModelManager.h"
#include "Engine/Graphics/ParticlePSO.h"
#include "Engine/Graphics/DirectionalLight.h"
#include "Engine/Graphics/Camera.h"

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#endif

GameScene::GameScene(
	Engine::DirectXCommon& dxCommon,
	Engine::ModelManager& modelManager,
	Engine::ParticlePSO& particlePSO,
	Engine::DirectionalLight& directionalLight,
	Engine::Camera& camera,
	Engine::Audio& audio)
	: dxCommon_(dxCommon),
	modelManager_(modelManager),
	particlePSO_(particlePSO),
	directionalLight_(directionalLight),
	camera_(camera),
	audio_(audio) {
}

void GameScene::Initialize() {
	sceneNo_ = GAME;

	selectedSoundIndex_ = 0;
	emitRequested_ = false;
	clearRequested_ = false;

	/*-------------------- モデルの初期化 --------------------*/

	/*-------------------- スプライトの初期化 --------------------*/

	/*-------------------- パーティクルの初期化 --------------------*/
	// 板ポリのモデルを読み込む
	Engine::Model* planeModel = modelManager_.LoadModel("CG3Particle.obj");

	// Particleの初期化
	particle_.Initialize(&dxCommon_, &particlePSO_, &directionalLight_);
	particle_.SetModel(planeModel);

	// 起動時に一度生成
	particle_.Emit();

	/*-------------------- 音声の初期化 --------------------*/
	soundEntries_ = {
		{ "Fanfare", "resources/Audio/fanfare.wav",{} },
		{ "Mokugyo", "resources/Audio/mokugyo.wav",{} },
		{ "Start", "resources/Audio/start.wav",{} },
		{ "Play", "resources/Audio/play.mp3",{} },
	};

	// 音声ファイルを最初に一度だけ読み込む
	for (SoundEntry& entry : soundEntries_) {
		entry.soundData = audio_.AudioLoadFile(entry.filePath);
	}
}

void GameScene::Update(float deltaTime) {
	if (clearRequested_) {
		particle_.ClearParticles();
		clearRequested_ = false;
	}

	if (emitRequested_) {
		particle_.Emit();
		emitRequested_ = false;
	}

	particle_.Update(camera_, deltaTime);
}

void GameScene::Draw() {
	particle_.Draw();
}

void GameScene::DrawDebugUI() {
#ifdef USE_IMGUI

	ImGui::Text("DebugCamera");
	// デバッグカメラを起動
	bool debugMode = camera_.GetDebugMode();
	if (ImGui::Checkbox("Enable", &debugMode)) {
		camera_.SetDebugMode(debugMode);
	}
	// cameraの位置をリセット
	if (ImGui::Button("Reset")) {
		camera_.ResetDebugCamera();
	}

	ImGui::Separator();
	ImGui::Text("Particle Emitter");

	// 現在のエミッター設定を取得
	Engine::Emitter emitter = particle_.GetEmitter();

	const uint32_t minCount = 1;
	const uint32_t maxCount = 200;

	// 発生数
	bool changed = ImGui::SliderScalar("Spawn Count", ImGuiDataType_U32, &emitter.count, &minCount, &maxCount, nullptr, ImGuiSliderFlags_AlwaysClamp);

	// 発生位置
	changed |= ImGui::DragFloat3("Emitter Position", &emitter.transform.translate.x, 0.01f);

	// 発生間隔
	if (ImGui::SliderFloat("Interval (sec)", &emitter.frequency, 0.05f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
		emitter.frequencyTime = 0.0f;
		changed = true;
	}

	// 変更した設定を反映
	if (changed) {
		particle_.SetEmitter(emitter);
	}

	// 自動発生の切り替え
	bool autoEmit = particle_.IsAutoEmit();

	if (ImGui::Checkbox("Auto Emit", &autoEmit)) {
		particle_.SetAutoEmit(autoEmit);
	}

	// 手動生成
	if (ImGui::Button("Emit")) {
		emitRequested_ = true;
	}

	ImGui::SameLine();

	// 全消去
	if (ImGui::Button("Clear")) {
		clearRequested_ = true;
	}

	// 生存数
	ImGui::Text("Alive: %u", particle_.GetParticleCount());

	ImGui::Separator();
	// パーティクルのBillboardかを変更
	bool billboardEnabled = particle_.IsBillboardEnabled();
	// BillboardのON/OFF
	if (ImGui::Checkbox("Billboard", &billboardEnabled)) {
		particle_.SetBillboardEnabled(billboardEnabled);
	}

	// Fieldが有効かを変更
	bool fieldEnabled = particle_.IsFieldEnabled();
	// FieldのON/OFF
	if (ImGui::Checkbox("Field", &fieldEnabled)) {
		particle_.SetFieldEnabled(fieldEnabled);
	}

	ImGui::Separator();
	// パーティクルのUV,Lightingを編集
	ImGui::Text("Particle UV&Lighting");

	// パーティクル全体の変換
	Vector3 scale = particle_.GetScale();
	Vector3 rotate = particle_.GetRotate();
	Vector3 translate = particle_.GetTranslate();

	if (ImGui::DragFloat3(
		"Scale", &scale.x, 0.01f, 0.01f, 100.0f)) {
		particle_.SetScale(scale);
	}

	if (ImGui::DragFloat3("Rotate", &rotate.x, 0.01f)) {
		particle_.SetRotate(rotate);
	}

	if (ImGui::DragFloat3("Translate", &translate.x, 0.01f)) {
		particle_.SetTranslate(translate);
	}

	// パーティクルの共通の色
	Vector4 color = particle_.GetColor();

	if (ImGui::ColorEdit4(
		"UV Color", &color.x, ImGuiColorEditFlags_Float)) {
		particle_.SetColor(color);
	}

	// パーティクルの共通のUV
	Transform uv = particle_.GetUVTransform();
	bool uvChanged = false;

	uvChanged |= ImGui::DragFloat2("UV Scale", &uv.scale.x, 0.01f, 0.01f, 10.0f);
	uvChanged |= ImGui::DragFloat2("UV Translate", &uv.translate.x, 0.01f);
	uvChanged |= ImGui::DragFloat("UV Rotate", &uv.rotate.z, 0.01f);

	if (uvChanged) {
		particle_.SetUVTransform(uv);
	}


	ImGui::Separator();
	// Lightを調整
	if (ImGui::CollapsingHeader("Light")) {
		Vector4 color = directionalLight_.GetColor();
		Vector3 direction = directionalLight_.GetDirection();
		float intensity = directionalLight_.GetIntensity();
		if (ImGui::ColorEdit4("Color", &color.x/*, ImGuiColorEditFlags_Float*/)) {	// 色を変更
			directionalLight_.SetColor(color);
		}
		if (ImGui::DragFloat3("Direction", &direction.x, 0.01f)) {					// 向きを変更
			directionalLight_.SetDirection(direction);
		}
		if (ImGui::DragFloat("Intensity", &intensity, 0.01f, 0.0f, 10.0f)) {		// 輝度を変更
			directionalLight_.SetIntensity(intensity);
		}
	}

	ImGui::Separator();
	if (ImGui::CollapsingHeader("Audio")) {
		if (soundEntries_.empty()) {
			// 音声が無ければ操作項目を非表示に
			ImGui::Text("No sound data");

		} else {
			if (ImGui::BeginCombo("Sound Type", soundEntries_[selectedSoundIndex_].displayName.c_str())) {
				// 再生する音声を選択
				for (int i = 0; i < static_cast<int>(soundEntries_.size()); ++i) {
					const bool isSelected = selectedSoundIndex_ == i;
					// 選択肢を表示
					if (ImGui::Selectable(soundEntries_[i].displayName.c_str(), isSelected)) {
						selectedSoundIndex_ = i;
					}
					// 選んだ選択肢をデフォルトフォーカスにする
					if (isSelected) {
						ImGui::SetItemDefaultFocus();
					}
				}

				ImGui::EndCombo();
			}

			// Soundの再生
			if (ImGui::Button("Play Sound")) {
				audio_.AudioPlayWave(soundEntries_[selectedSoundIndex_].soundData);
			}

			// 音声の重なりが許可されているか
			bool allowOverlap = audio_.GetAllowOverlap();
			// 音声の重なりの許可を切り替える
			ImGui::SameLine();
			if (ImGui::Checkbox("Allow Sound Overlap", &allowOverlap)) {
				audio_.SetAllowOverlap(allowOverlap);
			}

			// 再生を即座に停止
			if (ImGui::Button("Stop Sounds")) {
				audio_.StopAllSounds();
			}
		}
	}

#endif
}

void GameScene::Finalize() {
	// 現在のAudioは個別停止ではなく全停止で対応
	audio_.StopAllSounds();

	// 再生を止めてから波形データを解放
	soundEntries_.clear();

	particle_.ClearParticles();
}