#include "PauseScene.h"
#include "1. Scene\GameScene\GameScene.h"
#include "1. Scene\TitleScene\TitleScene.h"
#include "App\App.h"
#include "Sprite\SpriteRenderer.h"
#include <algorithm>
#include <format>
#include <iterator>
#include <string>

namespace {
	using Engine::Vec2;
	using Engine::Color;

	// 메뉴 항목. 순서 = 커서 번호
	constexpr std::string_view kItems[] = { "RESUME", "RETRY", "TITLE" };

	constexpr int kItemCount = static_cast<int>(std::size(kItems));
	enum MenuItem { Resume = 0, Retry = 1, Title = 2 }; // switch 에서 0, 1, 2 대신 이름으로
}

bool PauseScene::OnEnter(Engine::App& app)
{
	// GameScene 이 이미 읽어 둔 폰트 → 캐시가 같은 것을 돌려준다 (로그에 "텍스처 로드" 가 안 찍힌다)
	return m_font.Init(app.GetResources().GetTexture(L"Assets/font_ascii.png"), 20, 32);
}

void PauseScene::Update(Engine::App& app, float /*dt*/)
{
	const auto& input = app.GetInput();

	if (input.IsPressed(VK_UP))
		m_cursor = (m_cursor - 1 + kItemCount) % kItemCount;
	if (input.IsPressed(VK_DOWN))
		m_cursor = (m_cursor + 1) % kItemCount;

	if (input.IsPressed(VK_ESCAPE)) {
		app.PopScene();
		return;
	}

	if (input.IsPressed(VK_RETURN)) {
		switch (m_cursor) {
		case MenuItem::Resume:
			app.PopScene();
			break;
		case Retry:
			app.ChangeScene(std::make_unique<GameScene>());
			break; // 스택 전부(게임+일시정지) 교체
		case Title:
			app.ChangeScene(std::make_unique<TitleScene>());
			break;
		}
	}

}

void PauseScene::Draw(Engine::App& app, Engine::SpriteRenderer& renderer)
{
	const float screenW = static_cast<float>(app.GetWidth());
	const float screenH = static_cast<float>(app.GetHeight());

	// 이 Draw 는 GameScene::Draw "다음에" 불린다 → 반투명 검정이 게임 화면 전체를 덮어 어둡게
	renderer.DrawRect(Engine::Rect{ 0, 0, screenW, screenH }, Color{ 0.0f, 0.0f, 0.0f, 0.6f });

	// 제목: 가운데 정렬
	constexpr std::string_view kTitle = "PAUSE";
	const float titleX = (screenW - m_font.MeasureWidth(kTitle, 2.0f)) * 0.5f;
	m_font.Draw(renderer, kTitle, Vec2{ titleX, 180.0f }, 2.0f, Color{ 1.0f, 0.9f, 0.3f, 1.0f });

	// 메뉴: 항목마다 가운데 정렬하면 길이가 달라 왼쪽 끝이 들쭉날쭉 → "가장 긴 줄" 기준으로 한 x 에 왼쪽 정렬
	float menuW = 0.0f;
	for (std::string_view item : kItems)
		menuW = std::max(menuW, m_font.MeasureWidth(item));
	menuW += m_font.MeasureWidth("> ");
	const float menuX = (screenW - menuW) * 0.5f;

	for (int i = 0; i < kItemCount; ++i) {
		const bool selected = (i == m_cursor);
		// 고정폭 폰트라 "> " 와 "  " 의 폭이 같다 → 커서가 움직여도 글자가 흔들리지 않는다
		const std::string text = std::format("{}{}", selected ? "> " : "  ", kItems[i]);
		m_font.Draw(renderer, text, Vec2{ menuX, 300.0f + i * 50.0f }, 1.0f,
			selected ? Engine::Colors::White : Color{ 0.6f, 0.6f, 0.6f, 1.0f });
	}
}