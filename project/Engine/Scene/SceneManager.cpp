#include "SceneManager.h"
#include "Engine/Base/DirectXCommon.h"

#include <cassert>
#include <utility>

namespace Engine {

    void SceneManager::Initialize(DirectXCommon& dxCommon) {
        dxCommon_ = &dxCommon;
    }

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

        currentScene_ = std::move(nextScene);

        if (currentScene_) {
            currentScene_->Initialize();
        }
    }

    void SceneManager::Update(float deltaTime) {
        if (currentScene_) {
            currentScene_->Update(deltaTime);
        }
    }

    void SceneManager::Draw() {
        if (currentScene_) {
            currentScene_->Draw();
        }
    }

    void SceneManager::DrawDebugUI() {
        if (currentScene_) {
            currentScene_->DrawDebugUI();
        }
    }

    void SceneManager::Finalize() {
        if (currentScene_) {
            dxCommon_->WaitForGPU();

            currentScene_->Finalize();
            currentScene_.reset();
        }
    }

}