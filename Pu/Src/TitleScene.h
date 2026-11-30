#pragma once
#include "Scene\Scene.h"
#include "Texture\Texture.h"

class TitleScene : public Engine::Scene {
public:
	bool OnEnter(Engine::App& app) override;
	void Update(Engine::App& app, float dt) override;
	void Draw(Engine::App& app, Engine::SpriteRenderer& renderer) override;

private:
	Engine::Texture m_logo;
	Engine::Texture m_pressEnter;
	Engine::Texture m_puyoSheet;

	float m_time = 0.0f; // 씬이 시작된 뒤 지난 시간 
};