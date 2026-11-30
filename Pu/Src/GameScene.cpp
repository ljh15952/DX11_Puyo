#include "TitleScene.h"
#include "GameScene.h"
#include "App\App.h"
#include <cmath>


namespace {

	// ---------- 게임(Pu) 전용 데이터: 엔진이 아니라 게임 쪽에 둔다 ----------
	// using: 긴 이름에 짧은 별명
	using Engine::Rect;
	using Engine::Color;

	// 뿌요 색 (흰색 시트에 곱해지는 틴트)
	// constexpr: 컴파일할 때 값이 정해지는 상수 (#define 대신)
	constexpr Color kPuyoRed{ 1.00f, 0.35f, 0.35f, 1.0f };
	constexpr Color kPuyoGreen{ 0.40f, 1.00f, 0.40f, 1.0f };
	constexpr Color kPuyoBlue{ 0.40f, 0.55f, 1.00f, 1.0f };
	constexpr Color kPuyoYellow{ 1.00f, 0.95f, 0.35f, 1.0f };
	constexpr Color kPuyoPurple{ 0.80f, 0.45f, 1.00f, 1.0f };

	// 시트 안 프레임 위치 (픽셀). 한 칸 40x40 이 가로로 4개
	constexpr float kFrameSize = 40.0f;
	// 몇 번째 프레임인지 → 시트의 잘라 올 영역
	// constexpr 함수: 컴파일 시점에도 계산할 수 있는 함수
	constexpr Rect PuyoFrame(int index)
	{
		return Rect{ index * kFrameSize, 0.0f, kFrameSize, kFrameSize };
	}
	enum PuyoFace { FaceNormal = 0, FaceBlink = 1, FaceHappy = 2, FaceSurprised = 3 };  // enum: 이름 붙은 정수 상수 묶음


	constexpr float kCell = 40.0f;
	constexpr float kBoardX = 280.0f;   // (800 - 6*40) / 2
	constexpr float kBoardY = 60.0f;
}

bool GameScene::OnEnter(Engine::App& app) {

	if (!m_puyoSheet.Load(app.GetGraphics().GetDevice(), L"Assets/puyo_sheet.png"))
	{
		MessageBoxW(nullptr, L"Assets/puyo_sheet.png 를 읽지 못했습니다", L"Error", MB_OK);
		return false;
	}
	return true;

}

void GameScene::Update(Engine::App& app, float dt)
{
	const auto& input = app.GetInput();

	if (input.IsPressed(VK_ESCAPE))
		app.ChangeScene(std::make_unique<TitleScene>());

	// ← → : 누른 순간 한 칸만 (IsPressed). 0 ~ 5 열 밖으로 못 나가게
	if (input.IsPressed(VK_LEFT) && m_column > 0)
		--m_column;
	if (input.IsPressed(VK_RIGHT) && m_column < 5)
		++m_column;

	// ↓ : 누르고 있는 동안 5배 속도 (IsDown)
	float speed = input.IsDown(VK_DOWN) ? 600.0f : 120.0f;
	m_fallY += speed * dt;


	if (m_fallY > kCell * 11)
		m_fallY = 0.0f; // 바닥(12번째 칸)에 닿으면 맨 위로

	// 3초마다 0.15초 동안 눈 깜빡임
	// std::fmod(a, b): 실수 나머지 (a % b 의 float 버전). t 가 0~3 사이를 반복하게 만든다
	m_face = (std::fmod(app.GetTotalTime(), 3.0f) < 0.15f) ? FaceBlink : FaceNormal;

	if (input.IsDown(VK_SPACE))
		m_face = FaceHappy;

}

void GameScene::Draw(Engine::App& /*app*/, Engine::SpriteRenderer& renderer)
{
	// 보드 배경
	renderer.DrawRect(Rect{ kBoardX, kBoardY, kCell * 6, kCell * 12 }, Color{ 0.05f, 0.05f, 0.1f, 1.0f });
	// 떨어지는 2개짜리 (빨강 아래, 초록 위)
	renderer.DrawSprite(m_puyoSheet, Rect{ kBoardX + kCell * m_column, kBoardY + m_fallY, kCell, kCell }, PuyoFrame(m_face), kPuyoRed);
	renderer.DrawSprite(m_puyoSheet, Rect{ kBoardX + kCell * m_column, kBoardY + m_fallY - kCell, kCell, kCell }, PuyoFrame(m_face), kPuyoGreen);

	// 바닥 줄: 모든 프레임 × 다른 색 미리보기
	float bottomY = kBoardY + kCell * 11;
	renderer.DrawSprite(m_puyoSheet, Rect{ kBoardX + kCell * 0, bottomY, kCell, kCell }, PuyoFrame(FaceNormal), kPuyoBlue);
	renderer.DrawSprite(m_puyoSheet, Rect{ kBoardX + kCell * 1, bottomY, kCell, kCell }, PuyoFrame(FaceHappy), kPuyoYellow);
	renderer.DrawSprite(m_puyoSheet, Rect{ kBoardX + kCell * 3, bottomY, kCell, kCell }, PuyoFrame(FaceSurprised), kPuyoPurple);
	// source 없이 → 시트 전체(4프레임)가 한 칸에 납작하게 들어간다 (오버로드 차이 확인용)
	renderer.DrawSprite(m_puyoSheet, Rect{ kBoardX + kCell * 4, bottomY, kCell * 2, kCell / 2 });


	// 착지 미리보기: 같은 그림을 알파 0.35 로 → 반투명
	// Color 의 a 가 셰이더에서 텍스처 알파에 곱해진다 (텍스처 a × 틴트 a)
	renderer.DrawSprite(m_puyoSheet, Rect{ kBoardX + kCell * m_column, bottomY - kCell, kCell, kCell },
		PuyoFrame(FaceNormal), Color{ 1.00f, 0.35f, 0.35f, 0.35f });

}
