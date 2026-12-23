#pragma once
#include "Engine.h"
#include "3. Logic\PuyoLogic.h"
#include "4. View\PuyoView.h"


class GameScene :public Engine::Scene {
public:
	bool OnEnter() override;
	void Update(float dt) override;
	void Draw(Engine::SpriteRenderer& renderer) override;
	void OnFocusLost() override;

private:
	PuyoLogic m_logic;
	PuyoView  m_view;

	float m_gameOverTimer = 0.0f;

	std::shared_ptr<Engine::Sound> m_seMove;
	std::shared_ptr<Engine::Sound> m_seRotate;
	std::shared_ptr<Engine::Sound> m_sePop;
	int m_lastChain = 0;   // 지난 Update 때의 연쇄 수. 늘어났으면 "방금 터졌다"
};