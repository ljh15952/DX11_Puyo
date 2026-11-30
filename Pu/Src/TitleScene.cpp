#include "TitleScene.h"
#include "GameScene.h"   // Enter → GameScene 을 만들어야 하므로
#include "App\App.h"
#include <iterator>
#include <cmath>

namespace {
	
	using Engine::Rect;
	using Engine::Color;

	bool LoadOrShowError(Engine::Texture& tex, ID3D11Device* device, const wchar_t* path) {
		if (tex.Load(device, path))
			return true;
		// 문자열 합치기: std::wstring + const wchar_t* → std::wstring
		std::wstring msg = std::wstring(path) + L" 를 읽지 못했습니다";
		MessageBoxW(nullptr, msg.c_str(), L"Error", MB_OK);
		return false;
	}

	// 타이틀에 늘어놓을 뿌요 색 (GameScene 과 같은 값. 지금은 복사, 나중에 공용 헤더로 빼도 좋다)
	constexpr Color kColors[] = {
		{ 1.00f, 0.35f, 0.35f, 1.0f },   // 빨강
		{ 0.40f, 1.00f, 0.40f, 1.0f },   // 초록
		{ 0.40f, 0.55f, 1.00f, 1.0f },   // 파랑
		{ 1.00f, 0.95f, 0.35f, 1.0f },   // 노랑
		{ 0.80f, 0.45f, 1.00f, 1.0f },   // 보라
	};

}

bool TitleScene::OnEnter(Engine::App& app)
{
	ID3D11Device* device = app.GetGraphics().GetDevice();
	// && 단락 평가: 하나라도 실패하면 뒤는 실행 안 하고 바로 false
	return LoadOrShowError(m_logo, device, L"Assets/title_logo.png")
		&& LoadOrShowError(m_pressEnter, device, L"Assets/press_enter.png")
		&& LoadOrShowError(m_puyoSheet, device, L"Assets/puyo_sheet.png");
}

void TitleScene::Update(Engine::App& app, float dt)
{
	m_time += dt;

	const auto& input = app.GetInput();

	// VK_RETURN = Enter 키 (옛 타자기의 "캐리지 리턴"에서 온 이름)
	if (input.IsPressed(VK_RETURN))
		app.ChangeScene(std::make_unique<GameScene>());   // 예약만. 이 줄 뒤에 코드가 더 있어도 안전

	if (input.IsPressed(VK_ESCAPE))
		app.Quit();
}

void TitleScene::Draw(Engine::App& app, Engine::SpriteRenderer& renderer)
{
	// static_cast<float>: GetWidth() 가 int 라서 float 계산에 섞기 전에 변환
	float screenW = static_cast<float>(app.GetWidth());

	// 배경
	renderer.DrawRect(Rect{ 0, 0, screenW, static_cast<float>(app.GetHeight()) }, Color{ 0.08f, 0.08f, 0.15f, 1.0f });

	// 로고: 가로 가운데. 이미지 크기를 GetWidth/GetHeight 로 읽어서 하드코딩하지 않는다
	float logoW = static_cast<float>(m_logo.GetWidth());
	float logoH = static_cast<float>(m_logo.GetHeight());
	renderer.DrawSprite(m_logo, Rect{ (screenW - logoW) / 2, 120, logoW, logoH });

	// 뿌요 5개가 차례로 통통 튄다
	// sin 에 i * 0.6 을 더해 "위상"을 어긋나게 → 파도처럼 하나씩 늦게 튄다
	// std::abs(sin): 음수를 양수로 뒤집어 "바닥에서 튀어 오르는" 모양
	const float cell = 40.0f;
	float startX = (screenW - cell * std::size(kColors)) / 2;
	for (int i = 0; i < static_cast<int>(std::size(kColors)); ++i)
	{
		float bounce = std::abs(std::sin(m_time * 4.0f + i * 0.6f)) * 20.0f;
		renderer.DrawSprite(m_puyoSheet, Rect{ startX + cell * i, 300 - bounce, cell, cell },
			Rect{ 0, 0, 40, 40 }, kColors[i]);
	}

	// PRESS ENTER: 1초 주기로 0.6초 보이고 0.4초 숨김
	if (std::fmod(m_time, 1.0f) < 0.6f)
	{
		float w = static_cast<float>(m_pressEnter.GetWidth());
		float h = static_cast<float>(m_pressEnter.GetHeight());
		renderer.DrawSprite(m_pressEnter, Rect{ (screenW - w) / 2, 420, w, h }, Color{ 1.0f, 0.95f, 0.5f, 1.0f });
	}
}
