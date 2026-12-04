#include "PuyoView.h"
#include "3. Logic\PuyoLogic.h"
#include "Sprite\SpriteRenderer.h"   // 여기서는 실제로 함수를 부르므로 include
#include <cmath>
#include <format>   // std::format (C++20)
#include <string>

namespace
{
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

	// PuyoColor → 그릴 색. 배열 순서를 enum 순서(None, Red, Green, Blue, Yellow, Purple)와 똑같이 맞춘다
	constexpr Color kPuyoColors[] = {
		Color{0,0,0,0},  // None
		kPuyoRed, kPuyoGreen, kPuyoBlue, kPuyoYellow, kPuyoPurple,
	};
	Color ToColor(PuyoColor c) {
		return kPuyoColors[static_cast<int>(c)]; // enum class → int 는 명시적 변환이 필요
	}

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
}

bool PuyoView::Load(ID3D11Device* device)
{
	if (!m_sheet.Load(device, L"Assets/puyo_sheet.png"))
	{
		MessageBoxW(nullptr, L"Assets/puyo_sheet.png 를 읽지 못했습니다", L"Error", MB_OK);
		return false;
	}
	// 칸 20x32, 첫 글자 ' ', 16열 (기본값)
	if (!m_font.Load(device, L"Assets/font_ascii.png", 20, 32))
	{
		MessageBoxW(nullptr, L"Assets/font_ascii.png 를 읽지 못했습니다", L"Error", MB_OK);
		return false;
	}
	return true;
}

void PuyoView::Update(float totalTime, bool happy)
{
	m_face = (std::fmod(totalTime, 3.0f) < 0.15f) ? FaceBlink : FaceNormal;
	if (happy)
		m_face = FaceHappy;
}

void PuyoView::Draw(Engine::SpriteRenderer& renderer, const PuyoLogic& logic) const
{
	// 자주 쓰는 것을 지역 참조로 (복사X)
	const Board& board = logic.GetBoard();
	const auto& pair = logic.GetPair();

	renderer.DrawRect(Rect{ m_originX, m_originY, kCell * Board::kWidth, kCell * Board::kHeight },
		Color{ 0.05f, 0.05f, 0.1f, 1.0f });

	// ■ 람다(lambda): 함수 안에서 만드는 "이름 없는 작은 함수"
	//   [&] = 바깥 변수(renderer, this 의 멤버 등)를 참조로 가져다 쓴다 ("캡처")
	//   (int x, int y, PuyoColor c) = 인자,  { } = 몸통
	//   이 함수 안에서만 쓰는 반복 코드를 멤버 함수로 만들지 않고 짧게 묶을 때 쓴다
	auto drawPuyo = [&](int x, int y, PuyoColor c, int face)
		{
			if (c == PuyoColor::None || y < 0)   // 빈 칸, 보드 위쪽 바깥은 안 그림
				return;
			renderer.DrawSprite(m_sheet,
				Rect{ m_originX + kCell * x, m_originY + kCell * y, kCell, kCell },
				PuyoFrame(face), ToColor(c));
		};

	// (x, y) 가 이번에 지워질 칸인가
	// [&] 캡처로 logic.GetPopping() 을 본다. 최대 72칸이라 단순 반복으로 충분
	auto isPopping = [&](int x, int y)
		{
			for (const auto& c : logic.GetPopping())
				if (c.x == x && c.y == y)
					return true;
			return false;
		};

	// 깜빡임: 0.1초 주기로 0.05초 보이고 0.05초 숨김
	bool blinkOff = std::fmod(logic.GetPopTimer(), 0.1f) >= 0.05f;

	for (int y = 0; y < Board::kHeight; ++y) {
		for (int x = 0; x < Board::kWidth; ++x)
		{
			if (isPopping(x, y))
			{
				if (!blinkOff)
					drawPuyo(x, y, board.Get(x, y), FaceSurprised);   // 지워질 뿌요는 놀란 얼굴
			}
			else
			{
				drawPuyo(x, y, board.Get(x, y), m_face);
			}
		}
	}


	if (logic.GetPhase() == PuyoLogic::Phase::Control)
	{
		drawPuyo(pair.x, pair.y, pair.pivot, m_face);
		drawPuyo(pair.ChildX(), pair.ChildY(), pair.child, m_face);
	}

	// ---- NEXT 미리보기: 보드 오른쪽 ----
	// size 를 받게 해서 NEXT(크게)와 NEXT-NEXT(작게)를 같은 람다로
	auto drawPreview = [&](const PuyoLogic::PairColors& p, float x, float y, float size)
		{
			// 뒤판 (4px 여백)
			renderer.DrawRect(Rect{ x - 4, y - 4, size + 8, size * 2 + 8 }, Color{ 0.05f, 0.05f, 0.1f, 1.0f });
			// 나올 때 모양 그대로: child 가 위, pivot 이 아래
			renderer.DrawSprite(m_sheet, Rect{ x, y,        size, size }, PuyoFrame(FaceNormal), ToColor(p.child));
			renderer.DrawSprite(m_sheet, Rect{ x, y + size, size, size }, PuyoFrame(FaceNormal), ToColor(p.pivot));
		};

	const float previewX = m_originX + kCell * Board::kWidth + 24;
	drawPreview(logic.GetNextQueue()[0], previewX, m_originY, kCell);
	drawPreview(logic.GetNextQueue()[1], previewX + 10, m_originY + kCell * 2 + 24, kCell * 0.75f);

	// ---- 점수: NEXT-NEXT 아래 ----
	const float scoreY = m_originY + kCell * 5;
	m_font.Draw(renderer, "SCORE", previewX, scoreY);
	m_font.Draw(renderer, std::format("{:08}", logic.GetScore()), 
		previewX, scoreY + m_font.GetLineHeight());

	// ---- 연쇄 표시: 터지는 동안 보드 한가운데 ----
	if (logic.GetPhase() == PuyoLogic::Phase::Pop && logic.GetChain() > 0) {
		std::string text = std::format("{} CHAIN!", logic.GetChain());

		// 가운데 정렬: (보드 폭 - 글자 폭) / 2 만큼 오른쪽으로
		const float boardW = kCell * Board::kWidth;
		const float boardH = kCell * Board::kHeight;
		const float tx = m_originX + (boardW - m_font.MeasureWidth(text)) * 0.5f;
		const float ty = m_originY + (boardH - m_font.GetLineHeight()) * 0.5f;

		// 그림자 → 본문 순서. 2px 어긋난 검은 글자를 먼저 깔면 뿌요 위에서도 읽힌다
		m_font.Draw(renderer, text, tx + 2, ty + 2, 1.0f, Color{ 0.0f, 0.0f, 0.0f, 0.7f });
		m_font.Draw(renderer, text, tx, ty, 1.0f, Color{ 1.0f, 0.9f, 0.3f, 1.0f });
	}
}