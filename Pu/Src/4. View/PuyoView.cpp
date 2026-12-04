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
	using Engine::Vec2;
	// ※ MakeRect 는 using 이 없어도 불린다: 인자 타입(Engine::Vec2)의 namespace 에서도 함수를 찾아 주기 때문
	//   (ADL = 인자 의존 탐색. std::cout << x 의 operator<< 가 std:: 없이 찾아지는 것과 같은 원리)
	//   그래도 "어디서 온 이름인지" 보이도록 적어 둔다
	using Engine::MakeRect;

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

	// 보드 크기 (픽셀). 배경·미리보기 위치·연쇄 글자 가운데 정렬에 쓴다
	const Vec2 boardSize{ kCell * Board::kWidth, kCell * Board::kHeight };

	renderer.DrawRect(MakeRect(m_origin, boardSize), Color{ 0.05f, 0.05f, 0.1f, 1.0f });

	// ■ 람다(lambda): 함수 안에서 만드는 "이름 없는 작은 함수"
	//   [&] = 바깥 변수(renderer, this 의 멤버 등)를 참조로 가져다 쓴다 ("캡처")
	//   (int x, int y, PuyoColor c) = 인자,  { } = 몸통
	//   이 함수 안에서만 쓰는 반복 코드를 멤버 함수로 만들지 않고 짧게 묶을 때 쓴다
	auto drawPuyo = [&](int x, int y, PuyoColor c, int face)
		{
			if (c == PuyoColor::None || y < 0)   // 빈 칸, 보드 위쪽 바깥은 안 그림
				return;
			// 칸 번호(int) → 화면 픽셀(Vec2) 변환은 여기 한 곳에서만
			//  kCell * x 는 float * int = float 라서 중괄호 안에서도 축소 변환 에러가 안 난다
			const Vec2 pos = m_origin + Vec2{ kCell * x, kCell * y };
			renderer.DrawSprite(m_sheet, MakeRect(pos, Vec2{ kCell, kCell }),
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
	auto drawPreview = [&](const PuyoLogic::PairColors& p, Vec2 pos, float size)
		{
			// 뒤판 (4px 여백)
			renderer.DrawRect(MakeRect(pos - Vec2{ 4, 4 }, Vec2{ size + 8, size * 2 + 8 }), Color{ 0.05f, 0.05f, 0.1f, 1.0f });
			// 나올 때 모양 그대로: child 가 위, pivot 이 아래
			const Vec2 cell{ size, size };
			renderer.DrawSprite(m_sheet, MakeRect(pos,                    cell), PuyoFrame(FaceNormal), ToColor(p.child));
			renderer.DrawSprite(m_sheet, MakeRect(pos + Vec2{ 0, size }, cell), PuyoFrame(FaceNormal), ToColor(p.pivot));
		};

	// 보드 오른쪽 24px 옆
	const Vec2 previewPos = m_origin + Vec2{ boardSize.x + 24, 0 };
	drawPreview(logic.GetNextQueue()[0], previewPos, kCell);
	drawPreview(logic.GetNextQueue()[1], previewPos + Vec2{ 10, kCell * 2 + 24 }, kCell * 0.75f);

	// ---- 점수: NEXT-NEXT 아래 ----
	const Vec2 scorePos = previewPos + Vec2{ 0, kCell * 5 };
	m_font.Draw(renderer, "SCORE", scorePos);
	m_font.Draw(renderer, std::format("{:08}", logic.GetScore()),
		scorePos + Vec2{ 0, m_font.GetLineHeight() });

	// ---- 연쇄 표시: 터지는 동안 보드 한가운데 ----
	if (logic.GetPhase() == PuyoLogic::Phase::Pop && logic.GetChain() > 0) {
		std::string text = std::format("{} CHAIN!", logic.GetChain());

		// 가운데 정렬: (보드 크기 - 글자 크기) / 2 만큼 안쪽으로
		//  x, y 를 한 번에 계산 → Vec2 연산자 덕분에 식이 수학 공식 모양 그대로
		const Vec2 textSize{ m_font.MeasureWidth(text), m_font.GetLineHeight() };
		const Vec2 textPos = m_origin + (boardSize - textSize) * 0.5f;

		// 그림자 → 본문 순서. 2px 어긋난 검은 글자를 먼저 깔면 뿌요 위에서도 읽힌다
		m_font.Draw(renderer, text, textPos + Vec2{ 2, 2 }, 1.0f, Color{ 0.0f, 0.0f, 0.0f, 0.7f });
		m_font.Draw(renderer, text, textPos, 1.0f, Color{ 1.0f, 0.9f, 0.3f, 1.0f });
	}

	// ---- 게임 오버: 보드를 어둡게 덮고 가운데에 글자 ----
	if (logic.IsGameOver()) {
		renderer.DrawRect(MakeRect(m_origin, boardSize), Color{ 0.0f, 0.0f, 0.0f, 0.6f });

		constexpr std::string_view kText = "GAME OVER";
		const Vec2 textSize{ m_font.MeasureWidth(kText), m_font.GetLineHeight() };
		const Vec2 textPos = m_origin + (boardSize - textSize) * 0.5f;
		m_font.Draw(renderer, kText, textPos + Vec2{ 2, 2 }, 1.0f, Color{ 0.0f, 0.0f, 0.0f, 0.7f });
		m_font.Draw(renderer, kText, textPos, 1.0f, Color{ 1.0f, 0.35f, 0.35f, 1.0f });
	}
}