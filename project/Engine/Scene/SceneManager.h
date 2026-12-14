#pragma once
#include <memory>
#include "BaseScene.h"

namespace Engine {

    class DirectXCommon;

    // 具体的なシーンの種類に依存せず、受け取ったシーンの所有と処理の呼び出しを管理する。
    class SceneManager {
    public:
        // シーンのGPUリソースを破棄する前に待機できるよう、共有描画基盤を参照する。
        void Initialize(DirectXCommon& dxCommon);

        // 旧シーンを終了・破棄し、新シーンを初期化する。
        // 必ず描画命令を記録していないフレーム境界で呼ぶこと
        void ChangeScene(std::unique_ptr<BaseScene> nextScene);

        // 現在のシーンへ秒単位の経過時間を渡し、更新処理を実行する。
        void Update(float deltaTime);
        // 共通のPreDrawとPostDrawの間で、現在のシーンの描画を実行する。
        void Draw();
        // ImGuiのBeginとEndの間で、現在のシーンの編集項目を登録する。
        void DrawDebugUI();
        // GPU完了後に現在のシーンを終了・破棄する。共有描画基盤は解放しない。
        void Finalize();

    private:
        // Gameが所有する描画基盤への非所有ポインタ。SceneManagerより長く保持する。
        DirectXCommon* dxCommon_ = nullptr;
        // 現在実行しているシーンの唯一の所有者。resetまたは置き換え時にシーンを破棄する。
        std::unique_ptr<BaseScene> currentScene_;
    };

}