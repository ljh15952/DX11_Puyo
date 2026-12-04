#pragma once
#include "Scene\Scene.h"
#include "3. Logic\PuyoLogic.h"
#include "4. View\PuyoView.h"


class GameScene :public Engine::Scene {
public:
	bool OnEnter(Engine::App& app) override;
	void Update(Engine::App& app, float dt) override;
	void Draw(Engine::App& app, Engine::SpriteRenderer& renderer) override;

private:
	PuyoLogic m_logic;
	PuyoView  m_view;

	float m_gameOverTimer = 0.0f;
};