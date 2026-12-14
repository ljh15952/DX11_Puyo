#include "pch.h"
#include "ResultScene.h"
#include "1. Scene\TitleScene\TitleScene.h"
#include "1. Scene\GameScene\GameScene.h"

using Engine::Vec2;
using Engine::Color;

bool ResultScene::OnEnter()
{
	if (!m_font.Init(GetResources().GetTexture(L"Assets/font_ascii.png"), 20, 32))
		return false;

	// 기록 비교·갱신
	auto& save = GetSave();
	const int best = save.GetInt("highScore", 0);
	m_newRecord = m_score > best;
	m_highScore = std::max(best, m_score);
	if (m_newRecord)
		save.SetInt("highScore", m_score);
	if (m_maxChain > save.GetInt("bestChain", 0))
		save.SetInt("bestChain", m_maxChain);
	// 바로 저장: 이 뒤에 게임이 죽거나 강제 종료돼도 기록은 남는다
	//  (둘 다 안 바뀌었으면 Save 는 아무것도 안 한다)
	save.Save();

	// 가로 메뉴: 버튼 160x48 × 2개 + 간격 40 = 폭 360
	// 덩어리 가운데 (400, 424) → 왼쪽 위 (220, 400). 예전 버튼과 같은 자리
	m_menu.SetLayout(Vec2{ GetScreenSize().x * 0.5f, 424.0f }, Vec2{ 160.0f, 48.0f }, 40.0f,
		Engine::MenuDirection::Horizontal);

	// 지정 초기화: 강조 테두리만 초록으로, 나머지는 기본 모양 그대로
	// { } 만 써도 되는 이유: SetStyle 의 매개변수 타입(ButtonStyle)을 컴파일러가 알기 때문
	m_menu.SetStyle({ .borderHighlight = Color{ 0.4f, 1.0f, 0.5f, 1.0f } });

	m_menu.AddItem("TITLE", [this] { ChangeScene<TitleScene>(); });
	m_menu.AddItem("RETRY", [this] { ChangeScene<GameScene>(); });
	m_menu.SetFocus(1);   // 처음 포커스 = RETRY. 버튼이 생긴 "뒤에" 불러야 한다
	return true;

}

void ResultScene::Update(float dt)
{
	m_time += dt;
	const auto& input = GetInput();

	if (input.IsPressed('R'))
		ChangeScene<GameScene>();


	m_menu.Update(input);   // ←→·Enter·Space·마우스
}

void ResultScene::Draw(Engine::SpriteRenderer& renderer)
{
	const float screenW = GetScreenSize().x;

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

	drawCentered(std::format("HI-SCORE  {:08}", m_highScore), 350.0f, 1.0f, Color{ 0.7f, 0.7f, 0.7f, 1.0f });

	// 신기록이면 RESULT 아래에서 빠르게 깜빡 (0.5초 주기)
	if (m_newRecord && std::fmod(m_time, 0.5f) < 0.3f)
		drawCentered("NEW RECORD!", 205.0f, 1.0f, Color{ 1.0f, 0.5f, 0.3f, 1.0f });

	// 0.5초 보이고 0.5초 숨기기
	if (std::fmod(m_time, 1.0f) < 0.5f)
		drawCentered("LEFT/RIGHT + ENTER   R: RETRY", 490.0f, 1.0f, Color{ 0.7f, 0.7f, 0.7f, 1.0f });

	m_menu.Draw(renderer, m_font);
}