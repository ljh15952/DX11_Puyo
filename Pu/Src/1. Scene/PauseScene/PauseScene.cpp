#include "pch.h"
#include "PauseScene.h"
#include "1. Scene\TitleScene\TitleScene.h"
#include "1. Scene\GameScene\GameScene.h"

namespace {
	using Engine::Vec2;
	using Engine::Color;
}

bool PauseScene::OnEnter()
{
	// GameScene 이 이미 읽어 둔 폰트 → 캐시가 같은 것을 돌려준다 (로그에 "텍스처 로드" 가 안 찍힌다)
	if (!m_font.Init(GetResources().GetTexture(L"Assets/font_ascii.png"), 20, 32))
		return false;

	// 덩어리 가운데 = (화면 절반, 360). 버튼 200x44 × 3개 + 간격 12 × 2 = 높이 156
	// → 위 끝 = 360 - 78 = 282. 버튼 y = 282, 338, 394
	m_menu.SetLayout(Vec2{ GetScreenSize().x * 0.5f, 360.0f }, Vec2{ 200.0f, 44.0f }, 12.0f);
	m_menu.SetOnCancel([this] { PopScene(); });   // ESC = RESUME 과 같은 일

	// 예전의 kItems 배열 + enum + switch 가 "글자와 할 일을 한 줄에" 로 합쳐졌다
	// 항목을 추가·순서 변경해도 고칠 곳이 이 한 줄뿐
	m_menu.AddItem("RESUME", [this] { PopScene(); });
	m_menu.AddItem("RETRY", [this] { ChangeScene<GameScene>(); }); // 스택 전부(게임+일시정지) 교체
	m_menu.AddItem("TITLE", [this] { ChangeScene<TitleScene>(); });
	return true;
}

void PauseScene::Update(float /*dt*/)
{
	m_menu.Update(GetInput()); // ↑↓·Enter·Space·ESC·마우스 전부 여기서
}

void PauseScene::Draw(Engine::SpriteRenderer& renderer)
{
	const Vec2 screen = GetScreenSize();
	const float screenW = screen.x;

	// 이 Draw 는 GameScene::Draw "다음에" 불린다 → 반투명 검정이 게임 화면 전체를 덮어 어둡게
	//  Vec2{} = (0, 0). MakeRect(위치, 크기) 로 화면 전체
	renderer.DrawRect(Engine::MakeRect(Vec2{}, screen), Color{ 0.0f, 0.0f, 0.0f, 0.6f });

	// 제목: 가운데 정렬
	constexpr std::string_view kTitle = "PAUSE";
	const float titleX = (screenW - m_font.MeasureWidth(kTitle, 2.0f)) * 0.5f;
	m_font.Draw(renderer, kTitle, Vec2{ titleX, 180.0f }, 2.0f, Color{ 1.0f, 0.9f, 0.3f, 1.0f });

	m_menu.Draw(renderer, m_font);
}