#pragma once
#include "Scene\Scene.h"
#include "Texture\Texture.h"
#include <memory>

class TitleScene : public Engine::Scene {
public:
	bool OnEnter(Engine::App& app) override;
	void Update(Engine::App& app, float dt) override;
	void Draw(Engine::App& app, Engine::SpriteRenderer& renderer) override;

private:
	std::shared_ptr<Engine::Texture> m_logo;
	std::shared_ptr<Engine::Texture> m_pressEnter;
	std::shared_ptr<Engine::Texture> m_puyoSheet;

	float m_time = 0.0f; // 씬이 시작된 뒤 지난 시간 
};