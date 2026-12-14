#include "SceneManager.h"
#include "Engine/Base/DirectXCommon.h"

#include <cassert>
#include <utility>

namespace Engine {

    // -------------------- 共有描画基盤の登録 --------------------
    void SceneManager::Initialize(DirectXCommon& dxCommon) {
        dxCommon_ = &dxCommon;
    }

    // -------------------- シーンの切り替え --------------------
    void SceneManager::ChangeScene(
        std::unique_ptr<BaseScene> nextScene) {

        assert(dxCommon_ != nullptr);
        if (dxCommon_ == nullptr) {
            return;
        }

        if (currentScene_) {
            // GPUが旧シーンを使い終わるまで待つ
            dxCommon_->WaitForGPU();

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

    // -------------------- 現在のシーンの更新 --------------------
    void SceneManager::Update(float deltaTime) {
        if (currentScene_) {
            currentScene_->Update(deltaTime);
        }
    }

    // -------------------- 現在のシーンの描画 --------------------
    void SceneManager::Draw() {
        if (currentScene_) {
            currentScene_->Draw();
        }
    }

    // -------------------- 現在のシーンの編集項目登録 --------------------
    void SceneManager::DrawDebugUI() {
        if (currentScene_) {
            currentScene_->DrawDebugUI();
        }
    }

    // -------------------- シーン管理の終了 --------------------
    void SceneManager::Finalize() {
        if (currentScene_) {
            dxCommon_->WaitForGPU();

            currentScene_->Finalize();
            currentScene_.reset();
        }
    }

}