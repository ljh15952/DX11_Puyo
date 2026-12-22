#include "pch.h"
#include "TitleScene.h"
#include "1. Scene\GameScene\GameScene.h"

namespace {

	using Engine::Rect;
	using Engine::Color;
	using Engine::Vec2;
	using Engine::MakeRect;

	// 타이틀에 늘어놓을 뿌요 색 (GameScene 과 같은 값. 지금은 복사, 나중에 공용 헤더로 빼도 좋다)
	constexpr Color kColors[] = {
		{ 1.00f, 0.35f, 0.35f, 1.0f },   // 빨강
		{ 0.40f, 1.00f, 0.40f, 1.0f },   // 초록
		{ 0.40f, 0.55f, 1.00f, 1.0f },   // 파랑
		{ 1.00f, 0.95f, 0.35f, 1.0f },   // 노랑
		{ 0.80f, 0.45f, 1.00f, 1.0f },   // 보라
	};

}

bool TitleScene::OnEnter()
{
	auto& res = GetResources();
	m_logo = res.GetTexture(L"Assets/title_logo.png");
	m_pressEnter = res.GetTexture(L"Assets/press_enter.png");
	m_puyoSheet = res.GetTexture(L"Assets/puyo_sheet.png");


	// 하나라도 nullptr 이면 실패 (원인 파일명은 로그에)
	//  아래에서 로고 높이를 읽으니까 검사를 "먼저" 한다 (nullptr->GetHeight() = 크래시)
	if (!m_logo || !m_pressEnter || !m_puyoSheet)
		return false;

	// 소리는 없어도 게임은 된다 → 실패(nullptr)해도 OnEnter 를 실패시키지 않는다
	//  (Audio::Play 가 nullptr 를 조용히 무시한다. 원인은 로그에)
	m_seStart = res.GetSound(L"Assets/Sounds/ui_confirm.wav");

	if (!m_font.Init(res.GetTexture(L"Assets/font_ascii.png"), 20, 32))
		return false;

	// 없으면(첫 실행) 0
	m_highScore = GetSave().GetInt("highScore", 0);

	// ---- 등장 연출 ----
// 로고: 화면 위 밖(-높이)에서 시작 → 0.2초 쉬고 → 0.9초 동안 y 120 으로 떨어져 통통 튄다
//  다 떨어지면 Call 이 PRESS ENTER 의 "숨쉬기"(0.2 ↔ 1.0 을 계속 오가기)를 시작한다
//  Call 안의 RunAction = "액션이 도는 중에 새 액션 넣기" → ActionManager 의 대기열로 간다
	m_logoY = -static_cast<float>(m_logo->GetHeight());
	RunAction(Engine::Sequence(
		Engine::Wait(0.2f),
		Engine::TweenTo(&m_logoY, 120.0f, 0.9f, Engine::Ease::OutBounce),
		Engine::Call([this] {
			m_pressAlpha = 1.0f;
			RunAction(Engine::RepeatForever(Engine::Sequence(
				Engine::TweenTo(&m_pressAlpha, 0.2f, 0.6f, Engine::Ease::InOutSine),
				Engine::TweenTo(&m_pressAlpha, 1.0f, 0.6f, Engine::Ease::InOutSine))));
			})));

	return true;
}

void TitleScene::Update(float dt)
{
	m_time += dt;

	const auto& input = GetInput();
	
	if (input.IsPressed(VK_RETURN) || input.IsMousePressed(Engine::MouseButton::Left)) {
		// 재생 직후 이 씬은 사라지지만 소리는 끝까지 난다
		//  (Audio 가 shared_ptr 를 들고 있어서 캐시 정리에도 데이터가 살아 있다)
		GetAudio().Play(m_seStart);
		ChangeScene<GameScene>();
	}

	if (input.IsPressed(VK_ESCAPE))
		Quit();

#ifdef _DEBUG
	// 오른쪽 클릭 = 좌표 확인용 (출력 창·로그 파일에 찍힌다)
	if (input.IsMousePressed(Engine::MouseButton::Right)) {
		const Vec2 p = input.GetMousePos();
		Engine::Log::Debug("마우스 ({}, {})", p.x, p.y);
	}
#endif

}

void TitleScene::Draw(Engine::SpriteRenderer& renderer)
{
	// GetScreenSize(): int → float 변환은 Scene 베이스가 해 준다
	const Vec2 screen = GetScreenSize();
	const float screenW = screen.x;

	// 배경: 화면 전체. Vec2{} = (0, 0) → MakeRect(위치, 크기)
	renderer.DrawRect(MakeRect(Vec2{}, screen), Color{ 0.08f, 0.08f, 0.15f, 1.0f });

	// 로고: 가로 가운데. 이미지 크기를 GetWidth/GetHeight 로 읽어서 하드코딩하지 않는다
	float logoW = static_cast<float>(m_logo->GetWidth());
	float logoH = static_cast<float>(m_logo->GetHeight());
	// y 는 액션이 바꾸는 m_logoY (떨어지는 중이면 화면 위쪽, 다 떨어지면 120)
	renderer.DrawSprite(*m_logo, Rect{ (screenW - logoW) / 2, m_logoY, logoW, logoH });

	// 뿌요 5개가 차례로 통통 튄다
	// sin 에 i * 0.6 을 더해 "위상"을 어긋나게 → 파도처럼 하나씩 늦게 튄다
	// std::abs(sin): 음수를 양수로 뒤집어 "바닥에서 튀어 오르는" 모양
	const float cell = 40.0f;
	float startX = (screenW - cell * std::size(kColors)) / 2;
	for (int i = 0; i < static_cast<int>(std::size(kColors)); ++i)
	{
		float bounce = std::abs(std::sin(m_time * 4.0f + i * 0.6f)) * 20.0f;
		
		const Rect dest{ startX + cell * i, 300 - bounce, cell, cell };
		// 마우스가 이 뿌요 위에 있으면 웃는 얼굴
		const bool hover = Engine::Contains(dest, GetInput().GetMousePos());

		renderer.DrawSprite(*m_puyoSheet, dest, Rect{ hover ? 80.0f : 0.0f, 0, 40, 40 }, kColors[i]);
	}

	// PRESS ENTER: 깜빡임 대신 "숨쉬기". 불투명도는 액션이 0.2 ↔ 1.0 으로 천천히 바꾼다
	//  색의 a(알파)를 바꾸면 셰이더가 텍스처 색에 곱하고, 알파 블렌딩(5-5)으로 비쳐 보인다
	//  로고가 떨어지는 동안은 0 → 그리지 않는다
	if (m_pressAlpha > 0.0f)
	{
		float w = static_cast<float>(m_pressEnter->GetWidth());
		float h = static_cast<float>(m_pressEnter->GetHeight());
		renderer.DrawSprite(*m_pressEnter, Rect{ (screenW - w) / 2, 420, w, h },
			Color{ 1.0f, 0.95f, 0.5f, m_pressAlpha });
	}

	// 최고 점수: 아래쪽 가운데
	const std::string hi = std::format("HI-SCORE {:08}", m_highScore);
	m_font.Draw(renderer, hi, Vec2{ (screenW - m_font.MeasureWidth(hi)) * 0.5f, 520.0f }, 1.0f,
		Color{ 0.7f, 0.7f, 0.7f, 1.0f });
}
