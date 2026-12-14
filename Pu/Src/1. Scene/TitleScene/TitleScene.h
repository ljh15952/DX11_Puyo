#pragma once
#include "Engine.h"

class TitleScene : public Engine::Scene {
public:
	bool OnEnter() override;
	void Update(float dt) override;
	void Draw(Engine::SpriteRenderer& renderer) override;

private:
	std::shared_ptr<Engine::Texture> m_logo;
	std::shared_ptr<Engine::Texture> m_pressEnter;
	std::shared_ptr<Engine::Texture> m_puyoSheet;
	std::shared_ptr<Engine::Sound> m_seStart;

	Engine::BitmapFont m_font;
	int m_highScore = 0;   // 들어올 때 저장 데이터에서 한 번 읽어 둔다

	float m_time = 0.0f; // 씬이 시작된 뒤 지난 시간 
};