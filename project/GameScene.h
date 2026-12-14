#pragma once
#include "Engine/Scene/BaseScene.h"
#include "Engine/Resource/Model.h"

class GameScene : public BaseScene {
public:
	void Initialize()override;
	void Update()override;
	void Draw()override;
	void Finalize()override;

private:


};