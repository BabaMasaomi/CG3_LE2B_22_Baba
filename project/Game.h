#pragma once

#include <Windows.h>
#include "logger.h"
#include <format>			// フォーマットの自動指定をしてくれる(+安全策)
#include "WinApp.h"
#include "DirectXCommon.h"
#include "DXCManager.h"
#include "Input.h"
#include "TextureManager.h"
#include "ModelManager.h"
#include "Camera.h"
#include "DirectionalLight.h"
#include "SpritePSO.h"
#include "ParticlePSO.h"
#include "ParticleSystem.h"
#include "Audio.h"
#include "Engine/Scene/SceneManager.h"
// オブジェクト描画用
#include <memory>
#include <vector>
#include <string>
#include <chrono>
#include <stdexcept>
// Debug用のあれこれを使える様にする
#include <dbghelp.h>
#include <strsafe.h>
#include <dxgidebug.h>
// ImGui
#ifdef USE_IMGUI
#include "ImGuiManager.h"
#endif

// libのリンク
#pragma comment(lib, "Dbghelp.lib")


// COMの初期化と終了を管理する
class ComInitializer {
public:
	ComInitializer() {
		const HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

		if (FAILED(result)) {
			throw std::runtime_error("COMの初期化に失敗しました");
		}
	}

	~ComInitializer() {
		CoUninitialize();
	}

	// 初期化・終了の対応が崩れないようコピーを禁止
	ComInitializer(const ComInitializer&) = delete;
	ComInitializer& operator=(const ComInitializer&) = delete;
};


struct D3D12ResourceLeakChecker {
	~D3D12ResourceLeakChecker() {
		// リソースリークチェック
		Microsoft::WRL::ComPtr<IDXGIDebug1> debug;
		if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&debug)))) {
			debug->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_ALL);
			debug->ReportLiveObjects(DXGI_DEBUG_APP, DXGI_DEBUG_RLO_ALL);
			debug->ReportLiveObjects(DXGI_DEBUG_D3D12, DXGI_DEBUG_RLO_ALL);
		}
	}
};

// ゲーム全体を管理する
class Game {
public:
	// 初期化
	void Initialize();

	// 更新
	void Update();

	// 描画
	void Draw();

	// 終了
	void Finalize();

	// 終了フラグのチェック
	bool IsEndRequst() { return endRequst_; }

private:
	// 最初に初期化し、最後に終了する
	ComInitializer comInitializer_;

	// WinMainの頭に呼んで、正しくリークチェックする
	D3D12ResourceLeakChecker leakCheck_;

	// 音声を管理する構造体
	struct SoundEntry {
		std::string displayName;
		std::string filePath;
		Engine::SoundData soundData;
	};

	/*-------------------- ゲームの実行に必要な各機能とリソース --------------------*/
	Engine::WinApp winApp_;				// ウィンドウの生成とメッセージ処理
	Engine::DirectXCommon dxCommon_;	// DirectXの初期化、描画コマンドの実行とGPU同期

	Engine::DXCManager dxcManager_;				// HLSLシェーダーのコンパイル
	Engine::TextureManager textureManager_;		// テクスチャの読み込みとGPUリソースの管理
	Engine::ModelManager modelManager_;			// モデルの読み込み、生成と共有管理
	Engine::SpritePSO spritePSO_;				// スプライト描画用のパイプライン設定
	Engine::ParticlePSO particlePSO_;			// パーティクル描画用のパイプライン設定

	Engine::Input input_;							// キーボードとマウスの入力管理
	Engine::Camera camera_;							// カメラの操作とビュー・射影行列の管理
	Engine::DirectionalLight directionalLight_;		// 平行光源の設定と描画用データの管理

	Engine::Audio audio_;						// 音声ファイルの読み込みと再生・停止の管理
	std::vector<SoundEntry> soundEntries_;		// 音声の表示名、ファイルパスと読み込み済みデータの保持

	Engine::ParticleSystem particle_;	// パーティクルの生成、移動・寿命の更新とInstancing描画

	// 共通機能より後に宣言し先に破棄されるように
	Engine::SceneManager sceneManager_;

#ifdef USE_IMGUI
	// デバッグ用UIの初期化、フレーム処理と描画
	Engine::ImGuiManager imguiManager_;
#endif

	/*-------------------- 関数 --------------------*/


	/*-------------------- 変数 --------------------*/
	// Comboで現在選択している音声
	int selectedSoundIndex_ = 0;

	// ゲームループ前の時刻を記録
	std::chrono::steady_clock::time_point previousTime_ = std::chrono::steady_clock::now();

	// デルタタイムを取得
	float deltaTime_ = 0.0f;

	// ゲーム終了フラグ
	bool endRequst_ = false;
};