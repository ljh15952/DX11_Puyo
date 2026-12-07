#include "ResultScene.h"
#include "1. Scene\TitleScene\TitleScene.h"
#include "1. Scene\GameScene\GameScene.h"
#include "App\App.h"
#include "Sprite\SpriteRenderer.h"
#include <cmath>
#include <format>

using Engine::Vec2;
using Engine::Color;

bool ResultScene::OnEnter(Engine::App& app)
{
	return m_font.Init(app.GetResources().GetTexture(L"Assets/font_ascii.png"), 20, 32);
}

void ResultScene::Update(Engine::App& app, float dt)
{
	m_time += dt;
	const auto& input = app.GetInput();

	if(input.IsPressed(VK_RETURN))
		app.ChangeScene(std::make_unique<TitleScene>());
	else if(input.IsPressed('R'))   // 바로 다시 하기
		app.ChangeScene(std::make_unique<GameScene>());
}

void ResultScene::Draw(Engine::App& app, Engine::SpriteRenderer& renderer)
{
	const float screenW = static_cast<float>(app.GetWidth());

	// 가로 가운데 정렬로 한 줄 그리기 (이 씬은 전부 가운데 정렬이라 람다로)
	auto drawCentered = [&](std::string_view text, float y, float scale, const Color& color)
		{
			const float x = (screenW - m_font.MeasureWidth(text, scale)) * 0.5f;
			m_font.Draw(renderer, text, Vec2{ x, y }, scale, color);
		};

	drawCentered("RESULT", 120.0f, 2.0f, Color{ 1.0f, 0.9f, 0.3f, 1.0f }); // 정수 배율(2)이라 흐려지지 않는다
	drawCentered(std::format("SCORE     {:08}", m_score), 260.0f, 1.0f, Engine::Colors::White);
	drawCentered(std::format("MAX CHAIN {:8}", m_maxChain), 310.0f, 1.0f, Engine::Colors::White);
	// {:8} = 폭 8칸, 오른쪽 정렬(숫자 기본) → 위 SCORE 숫자와 오른쪽 끝이 맞는다

	// 0.5초 보이고 0.5초 숨기기
	if(std::fmod(m_time, 1.0f) < 0.5f)
		drawCentered("ENTER: TITLE   R: RETRY", 450.0f, 1.0f, Color{ 0.7f, 0.7f, 0.7f, 1.0f });
}