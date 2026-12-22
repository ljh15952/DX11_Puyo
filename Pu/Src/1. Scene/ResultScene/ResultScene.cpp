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


	// ---- 등장 연출 ----
	// 점수 카운트업: 0.3초 쉬고 1초 동안 0 → 점수 (OutCubic = 처음엔 빠르게, 끝에서 천천히)
	//  to 에 int(m_score)를 그대로 넣어도 된다: T 는 &m_shownScore(double*) 에서만 정해진다
	RunAction(Engine::Sequence(
		Engine::Wait(0.3f),
		Engine::TweenTo(&m_shownScore, m_score, 1.0f, Engine::Ease::OutCubic)));

	// 신기록: 카운트업이 끝날 때쯤(1.3초) 툭 튀어나오고(OutBack = 살짝 넘쳤다 돌아옴), 그 뒤로 계속 두근두근
	//  위 액션과 "따로" 넣었다 → ActionManager 가 둘을 동시에 진행한다
	//  Sequence 안에 RepeatForever 를 넣을 수도 있다 (액션을 담는 액션)
	if (m_newRecord) {
		RunAction(Engine::Sequence(
			Engine::Wait(1.3f),
			Engine::TweenTo(&m_recordScale, 1.0f, 0.4f, Engine::Ease::OutBack),
			Engine::RepeatForever(Engine::Sequence(
				Engine::TweenTo(&m_recordScale, 1.15f, 0.3f, Engine::Ease::InOutSine),
				Engine::TweenTo(&m_recordScale, 1.0f, 0.3f, Engine::Ease::InOutSine)))));
	}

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
	// 실제 점수(m_score) 대신 올라가는 중인 값. 소수점은 버리고 정수로 보여 준다
	drawCentered(std::format("SCORE     {:08}", static_cast<int>(m_shownScore)), 260.0f, 1.0f, Engine::Colors::White);
	drawCentered(std::format("MAX CHAIN {:8}", m_maxChain), 310.0f, 1.0f, Engine::Colors::White);
	// {:8} = 폭 8칸, 오른쪽 정렬(숫자 기본) → 위 SCORE 숫자와 오른쪽 끝이 맞는다

	drawCentered(std::format("HI-SCORE  {:08}", m_highScore), 350.0f, 1.0f, Color{ 0.7f, 0.7f, 0.7f, 1.0f });

	// 신기록: 배율(m_recordScale)은 액션이 바꾼다. 0 이면 아직 안 나온 것
	//  가로는 drawCentered 가 가운데 정렬, 세로는 글자 높이(32)의 절반을 기준으로 보정
	//  → 커지고 작아질 때 글자의 "가운데" 가 제자리에 있다 (안 하면 위쪽 끝을 기준으로 아래로만 커진다)
	//  ※ 1.15배처럼 정수가 아닌 배율은 글자가 살짝 흐려진다. 움직이는 동안이라 눈에 잘 띄지 않는다
	if (m_newRecord && m_recordScale > 0.0f) {
		const float y = 205.0f + m_font.GetLineHeight() * 0.5f * (1.0f - m_recordScale);
		drawCentered("NEW RECORD!", y, m_recordScale, Color{ 1.0f, 0.5f, 0.3f, 1.0f });
	}

	// 0.5초 보이고 0.5초 숨기기
	if (std::fmod(m_time, 1.0f) < 0.5f)
		drawCentered("LEFT/RIGHT + ENTER   R: RETRY", 490.0f, 1.0f, Color{ 0.7f, 0.7f, 0.7f, 1.0f });

	m_menu.Draw(renderer, m_font);
}