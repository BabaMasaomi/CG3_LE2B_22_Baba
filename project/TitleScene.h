#pragma once

#include "Engine/Scene/BaseScene.h"
#include "Audio.h"
#include <string>
#include <vector>

// ゲームのタイトルを管理
class TitleScene : public BaseScene {
public:
	void Initialize()override;
	void Update(float deltaTime) override;
	void Draw()override;
	void Finalize()override;

private:

};