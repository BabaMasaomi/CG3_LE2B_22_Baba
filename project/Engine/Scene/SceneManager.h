#pragma once
#include <memory>
#include "BaseScene.h"

namespace Engine {

    class DirectXCommon;

    class SceneManager {
    public:
        void Initialize(DirectXCommon& dxCommon);

        void ChangeScene(std::unique_ptr<BaseScene> nextScene);

        void Update(float deltaTime);
        void Draw();
        void DrawDebugUI();
        void Finalize();

    private:
        DirectXCommon* dxCommon_ = nullptr;
        std::unique_ptr<BaseScene> currentScene_;
    };

}