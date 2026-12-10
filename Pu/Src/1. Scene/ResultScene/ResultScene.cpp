#include "pch.h"
#include "ResultScene.h"
#include "1. Scene\TitleScene\TitleScene.h"
#include "1. Scene\GameScene\GameScene.h"

using Engine::Vec2;
using Engine::Color;
using Engine::Rect;

bool ResultScene::OnEnter()
{
	if (!m_font.Init(GetResources().GetTexture(L"Assets/font_ascii.png"), 20, 32))
		return false;

	// 버튼 2개를 가로로 나란히, 화면 가운데에
	// 화면 크기가 필요하니 생성자가 아니라 여기서 배치 (생성자에서는 m_app 이 아직 없다)
	constexpr float kW = 160.0f, kH = 48.0f, kGap = 40.0f, kY = 400.0f;
	const float left = (GetScreenSize().x - (kW * 2 + kGap)) * 0.5f;   // 800 이면 220

	// emplace_back(인자...): 인자를 Button 생성자에 그대로 넘겨 vector 안에서 바로 만든다
	//
	// [this] = "캡처": 람다가 이 씬의 포인터를 복사해서 들고 다닌다 → 람다 안에서 멤버 함수를 부를 수 있다
	// 이 람다는 ResultScene 의 멤버 함수 "안에서" 만들어졌으므로 protected 인 ChangeScene 도 부를 수 있다
	// 주의: 람다가 this 를 들고 있으니 씬보다 오래 살면 안 된다 → 버튼이 씬의 멤버라 씬과 함께 사라져서 안전
	m_buttons.emplace_back(Rect{ left,kY,kW,kH }, "TITLE", [this] {ChangeScene<TitleScene>();});
	m_buttons.emplace_back(Rect{ left + kW + kGap, kY, kW, kH }, "RETRY", [this] { ChangeScene<GameScene>(); });
	return true;


}

void ResultScene::Update(float dt)
{
	m_time += dt;
	const auto& input = GetInput();

	if (input.IsPressed(VK_RETURN))
		ChangeScene<TitleScene>();
	else if (input.IsPressed('R'))   // 바로 다시 하기
		ChangeScene<GameScene>();


	// auto& : 참조로 받는다. auto 만 쓰면 버튼이 "복사" 되어 복사본의 상태(m_pressed)만 바뀐다
	for (auto& button : m_buttons)
		button.Update(input); // 개인적으로 씬에서 버튼 업데이트 하고 싶지 않음, 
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

	// 0.5초 보이고 0.5초 숨기기
	if (std::fmod(m_time, 1.0f) < 0.5f)
		drawCentered("ENTER: TITLE   R: RETRY", 490.0f, 1.0f, Color{ 0.7f, 0.7f, 0.7f, 1.0f });

	for (const auto& button : m_buttons)
		button.Draw(renderer, m_font);
}