#include "SceneManager.h"
#include "Engine/Base/DirectXCommon.h"

#include <cassert>
#include <utility>

namespace Engine {

	/* -------------------- 共有描画基盤の登録 -------------------- */
	void SceneManager::Initialize(DirectXCommon& dxCommon) {
		// 後でシーンを破棄する際、GPUの完了を待てるようにするために、
		// DirectXの初期化、シーンの生成、シーンの初期化の3つはやらない
		dxCommon_ = &dxCommon;
	}

	/* -------------------- シーンの切り替え -------------------- */
	void SceneManager::ChangeScene(std::unique_ptr<BaseScene> nextScene) {
		assert(dxCommon_ != nullptr);
		// assertが無効なビルドでもここで止める
		if (dxCommon_ == nullptr) {
			return;
		}

		// 現在シーンがあるか確認
		if (currentScene_) {
			// GPUが旧シーンを使い終わるまで待つ
			dxCommon_->WaitForGPU();

			// 旧シーンを終了時処理・破棄する
			currentScene_->Finalize();
			currentScene_.reset();
		}

		// 呼び出し側から受け取ったシーンの所有権を、現在のシーンへ移す。
		currentScene_ = std::move(nextScene);

		if (currentScene_) {
			// 初回のシーン設定時も、切り替え時と同じ経路で初期化する。
			currentScene_->Initialize();
		}
	}

	/* -------------------- 現在のシーンの更新 -------------------- */
	void SceneManager::Update(float deltaTime) {
		// 必ず現在シーンがあるか確認
		if (currentScene_) {
			currentScene_->Update(deltaTime);
		}
	}

	/* -------------------- 現在のシーンの描画 -------------------- */
	void SceneManager::Draw() {
		// 必ず現在シーンがあるか確認
		if (currentScene_) {
			currentScene_->Draw();
		}
	}

	/* -------------------- 現在のシーンの編集項目登録 -------------------- */
	void SceneManager::DrawDebugUI() {
		// 必ず現在シーンがあるか確認
		if (currentScene_) {
			// ImGuiの編集内容を記述。実際に描画を行うのはImGuiManagerクラス
			currentScene_->DrawDebugUI();
		}
	}

	// -------------------- シーン管理の終了 --------------------
	void SceneManager::Finalize() {
		if (currentScene_) {
			// GPUの処理完了を待つ
			dxCommon_->WaitForGPU();

			// 現在シーンの終了時処理・破棄を呼ぶ
			currentScene_->Finalize();
			currentScene_.reset();
		}
	}

}