#include "Game.h"

using namespace Engine;

// クラッシュしたときにDumpファイルを出力する関数
static LONG WINAPI ExportDump(EXCEPTION_POINTERS* exceptionPointers) {
	// 時刻を取得して、時刻を名前に入れたファイルを作成。Dumpsディレクトリ以下に保存する
	SYSTEMTIME time;
	GetLocalTime(&time);
	wchar_t filePath[MAX_PATH] = { 0 };
	CreateDirectory(L"resources/Shaders/./Dumps", nullptr);
	StringCchPrintfW(filePath, MAX_PATH, L"./Dumps/%04d-%02d%02d-%02d%02d.dmp", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute);
	HANDLE dumpFileHandle = CreateFile(filePath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_WRITE | FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);
	// processID(このexeのID)とクラッシュ(例外)の発生したthreadIDを取得
	DWORD processID = GetCurrentProcessId();
	DWORD threadID = GetCurrentThreadId();
	// 設定情報を入力
	MINIDUMP_EXCEPTION_INFORMATION minidumpinfomation{ 0 };
	minidumpinfomation.ThreadId = threadID;
	minidumpinfomation.ExceptionPointers = exceptionPointers;
	minidumpinfomation.ClientPointers = TRUE;
	// Dumpを出力。MiniDumpNormalは最低限の情報を出力するフラグ
	MiniDumpWriteDump(GetCurrentProcess(), processID, dumpFileHandle, MiniDumpNormal, &minidumpinfomation, nullptr, nullptr);
	// 他に関連づけられているSEH例外ハンドラがあれば実行。通常プロセスは終了する
	return EXCEPTION_EXECUTE_HANDLER;
}

/*-------------------- エンジンの初期化 --------------------*/
void Game::Initialize() {
	// COM初期化
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);

	// 誰も捕捉しなかった場合に、捕捉する関数を登録
	SetUnhandledExceptionFilter(ExportDump);

	// Logファイルの準備
	std::ofstream logStream = CreateLogFile();

	// ゲームウィンドウの表示処理
	winApp_.Initialize();

	// DirectXの初期化	
	dxCommon_.Initialize(&winApp_);

	// DXCの初期化	
	dxcManager_.Initialize();

	// InPutの初期化	
	input_.Initialize(winApp_.GetHwnd());

	// TextureManagerの初期化	
	textureManager_.Initialize(&dxCommon_);

	// ModelManagerの初期化	
	modelManager_.Initialize(&dxCommon_, &textureManager_);

	// 
	dxCommon_.ExecuteCommandList();	// コマンドを実行
	dxCommon_.WaitForGPU();			// GPUを待機
	dxCommon_.ResetCommandList();	// commandListのReset

	// ImGuiの初期化
#ifdef USE_IMGUI
	imguiManager_.Initialize(&winApp_, &dxCommon_);
#endif

	// カメラの初期化	
	camera_.Initialize(winApp_.GetClientWidth(), winApp_.GetClientHeight(), &input_);

	// 平行光源の初期化	
	directionalLight_.Initialize(&dxCommon_);

	// SpritePSOの初期化	
	spritePSO_.Initialize(&dxCommon_, &dxcManager_);
	
	// ParticlePSOの初期化
	particlePSO_.Initialize(&dxCommon_, &dxcManager_);

	// Audioの初期化	
	audio_.Initialize();

	/*-------------------- モデルの初期化 --------------------*/

	/*-------------------- スプライトの初期化 --------------------*/

	/*-------------------- パーティクルの初期化 --------------------*/

	// 板ポリのモデルを読み込む
	Model* planeModel = modelManager_.LoadModel("CG3Particle.obj");

	// ParticleのInstancing描画
	particle_.Initialize(&dxCommon_, &particlePSO_, &directionalLight_);
	particle_.SetModel(planeModel);

	// 起動時に一度生成
	particle_.Emit();

	/*-------------------- 音声の初期化 --------------------*/
	// 音声読み込み
	soundEntries_ = {
		{ "Fanfare", "resources/Audio/fanfare.wav",{} },
		{ "Mokugyo", "resources/Audio/mokugyo.wav",{} },
		{ "Start", "resources/Audio/start.wav",{} },
		{ "Play", "resources/Audio/play.mp3",{} },
	};

	// 音声ファイルを最初に一度だけ読み込む
	for (SoundEntry& entry : soundEntries_) {
		entry.soundData = audio_.AudioLoadFile(entry.filePath.c_str());
	}

	// ゲームループ前の時刻を記録
	previousTime_ = std::chrono::steady_clock::now();

	// ログ出力
	Log(logStream, "Start logging!");
}

/*-------------------- 更新処理 --------------------*/
void Game::Update() {
	winApp_.ProcessMessage();

	// プロジェクトの種類問わず3種は固定配置
	input_.Update();
	camera_.Update();
	directionalLight_.Update();

	// このループでの現在時刻を記録
	const auto now = std::chrono::steady_clock::now();
	// デルタタイムを取得
	deltaTime_ = std::chrono::duration<float>(now - previousTime_).count();
	// 次回ループで直前の時間として使用
	previousTime_ = now;

	/// 
	/// ↓↓↓ 更新処理をここから追加 ↓↓↓
	/// 

	// 音声の更新
	audio_.Update();

	/// 
	/// ↑↑↑ 更新処理の追加ここまで ↑↑↑
	/// 

	// 終了リクエストを送る
	endRequst_ = winApp_.IsEndGame();
}

/*-------------------- 描画処理 --------------------*/
void Game::Draw() {
	dxCommon_.PreDraw();	// 描画前の処理

	// ImGui
#ifdef USE_IMGUI
	imguiManager_.Begin();	// 以下にImGuiの内容を記述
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
		particle_.Emit();
	}

	ImGui::SameLine();

	// 全消去
	if (ImGui::Button("Clear")) {
		particle_.ClearParticles();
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

	imguiManager_.End();	// 以上でImGuiの内容を終える
#endif

	// パーティクルを更新、描画
	particle_.Update(camera_, deltaTime_);
	particle_.Draw();

	// ImGuiの描画
#ifdef USE_IMGUI
	imguiManager_.Draw();
#endif

	dxCommon_.PostDraw();	// 描画後の処理
}

/*-------------------- 終了処理 --------------------*/
void Game::Finalize() {
	dxCommon_.WaitForGPU();

	// ImGuiの終了処理
#ifdef USE_IMGUI
	imguiManager_.Finalize();
#endif

	// 音声データの解放
	audio_.Finalize();

	// COMの終了処理
	CoUninitialize();
}
