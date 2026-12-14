#pragma once
#include "Engine/Scene/BaseScene.h"
#include "Engine/Graphics/ParticleSystem.h"
#include "Engine/Audio/Audio.h"

#include <string>
#include <vector>

namespace Engine {
    class DirectXCommon;
    class ModelManager;
    class ParticlePSO;
    class DirectionalLight;
    class Camera;
}

class GameScene : public BaseScene {
public:
    GameScene(
        Engine::DirectXCommon& dxCommon,
        Engine::ModelManager& modelManager,
        Engine::ParticlePSO& particlePSO,
        Engine::DirectionalLight& directionalLight,
        Engine::Camera& camera,
        Engine::Audio& audio);

    void Initialize() override;
    void Update(float deltaTime) override;
    void Draw() override;
    void DrawDebugUI() override;
    void Finalize() override;

private:
    struct SoundEntry {
        std::string displayName;
        std::string filePath;
        Engine::SoundData soundData;
    };

    // Gameが所有する共通機能への参照
    Engine::DirectXCommon& dxCommon_;
    Engine::ModelManager& modelManager_;
    Engine::ParticlePSO& particlePSO_;
    Engine::DirectionalLight& directionalLight_;
    Engine::Camera& camera_;
    Engine::Audio& audio_;

    // このシーンの固有データ
    Engine::ParticleSystem particle_;
    std::vector<SoundEntry> soundEntries_;
    int selectedSoundIndex_ = 0;

    bool emitRequested_ = false;
    bool clearRequested_ = false;
};