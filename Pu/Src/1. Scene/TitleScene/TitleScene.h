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


	// 액션이 바꾸는 값들. Draw 는 이 값을 읽어서 그리기만 한다
	float m_logoY = 120.0f;     // 로고 위쪽 y (OnEnter 에서 화면 위 밖으로 옮긴 뒤 떨어뜨린다)
	float m_pressAlpha = 0.0f;  // PRESS ENTER 불투명도 (0 = 안 보임, 1 = 다 보임)
};