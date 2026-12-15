#include "Game.h"
#include "App/Scene/GameScene.h"
#include "logger.h"
#include <dbghelp.h>
#include <strsafe.h>
#include <memory>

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
	//// COM初期化
	//CoInitializeEx(nullptr, COINIT_MULTITHREADED);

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

	// ここまでに記録したコマンドを送信し、完了を待って次の記録に備える。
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

	// ModelPSOの初期化	
	modelPSO_.Initialize(&dxCommon_, &dxcManager_);

	// SpritePSOの初期化	
	spritePSO_.Initialize(&dxCommon_, &dxcManager_);

	// ParticlePSOの初期化
	particlePSO_.Initialize(&dxCommon_, &dxcManager_);

	// Audioの初期化	
	audio_.Initialize();

	// シーンマネージャーを初期化
	sceneManager_.Initialize(dxCommon_);
	// 共通機能への参照をGameSceneへ渡し、シーン固有のモデル・テクスチャ・音声の初期化を任せる。
	sceneManager_.ChangeScene(std::make_unique<GameScene>(dxCommon_, modelManager_, modelPSO_, particlePSO_, directionalLight_, camera_, audio_));

	// ゲームループ前の時刻を記録
	previousTime_ = std::chrono::steady_clock::now();

	// ログ出力
	Log(logStream, "Start logging!");
}

/*-------------------- 更新処理 --------------------*/
void Game::Update() {
	winApp_.ProcessMessage();

	// 終了リクエストを送る
	endRequst_ = winApp_.IsEndGame();

	// プロジェクトの種類問わず3種は固定配置
	input_.Update();
	camera_.Update();
	directionalLight_.Update();

	// このループでの現在時刻を記録
	// 前回の更新からの経過時間を測り、シーン内の時間依存の動作に使用する。
	const auto now = std::chrono::steady_clock::now();
	// デルタタイムを取得
	deltaTime_ = std::chrono::duration<float>(now - previousTime_).count();
	// 次回ループで直前の時間として使用
	previousTime_ = now;

	/// 
	/// ↓↓↓ 更新処理をここから追加 ↓↓↓
	/// 

	// 音声の更新
	// シーン共通の再生管理として、再生を終えたSourceVoiceを回収する。
	audio_.Update();

	// シーン毎の更新処理
	sceneManager_.Update(deltaTime_);

	/// 
	/// ↑↑↑ 更新処理の追加ここまで ↑↑↑
	/// 	
}

/*-------------------- 描画処理 --------------------*/
void Game::Draw() {
	dxCommon_.PreDraw();	// 描画前の処理

	// ImGui
#ifdef USE_IMGUI
	imguiManager_.Begin();	// 以下にImGuiの内容を記述

	// 現在のシーンのImGuiの編集項目だけを登録
	sceneManager_.DrawDebugUI();

	imguiManager_.End();	// 以上でImGuiの内容を終える
#endif

	// シーン毎の描画処理
	sceneManager_.Draw();

	// ImGuiの描画
#ifdef USE_IMGUI
	imguiManager_.Draw();
#endif

	dxCommon_.PostDraw();	// 描画後の処理
}

/*-------------------- 終了処理 --------------------*/
void Game::Finalize() {
	// シーンの終了処理
	// シーンの音声停止と所有リソースの破棄を、AudioやPSOなどの共通機能の終了より先に行う。
	sceneManager_.Finalize();

	dxCommon_.WaitForGPU();

	// ImGuiの終了処理
#ifdef USE_IMGUI
	imguiManager_.Finalize();
#endif

	// 音声データの解放
	audio_.Finalize();
}
