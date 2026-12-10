#pragma once
#include "Engine.h"

// 게임 위에 얹히는 씬. 자기 배경을 반투명으로 그려서 아래 게임 화면이 비쳐 보인다

class PauseScene :public Engine::Scene {

public:
	bool OnEnter() override;
	void Update(float dt) override;
	void Draw(Engine::SpriteRenderer& renderer) override;

private:
	Engine::BitmapFont m_font;
	Engine::Menu m_menu; // 커서 번호(m_cursor)는 이제 Menu 안의 포커스가 맡는다
};