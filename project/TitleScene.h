#pragma once
#include "Engine/Scene/BaseScene.h"

class TitleScene : public BaseScene {
public:
	void Initialize()override;
	void Update()override;
	void Draw()override;
	void Finalize()override;

private:


};