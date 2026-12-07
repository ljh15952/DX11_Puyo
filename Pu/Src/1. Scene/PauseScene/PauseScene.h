#pragma once
#include "Scene\Scene.h"
#include "Font\BitmapFont.h"

// 게임 위에 얹히는 씬. 자기 배경을 반투명으로 그려서 아래 게임 화면이 비쳐 보인다

class PauseScene :public Engine::Scene {

public:
	bool OnEnter(Engine::App& app) override;
	void Update(Engine::App& app, float dt) override;
	void Draw(Engine::App& app, Engine::SpriteRenderer& renderer) override;

private:
	Engine::BitmapFont m_font;
	int m_cursor = 0; // 선택 중인 메뉴 번호 (kItems 의 인덱스)
};