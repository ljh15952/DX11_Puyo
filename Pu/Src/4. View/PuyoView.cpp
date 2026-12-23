#include "pch.h"
#include "PuyoView.h"
#include "3. Logic\PuyoLogic.h"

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

	using GameAssets::PuyoFace;
	using GameAssets::PuyoFrame;
	using GameAssets::PuyoTint;

	constexpr float kCell = 40.0f;
}

bool PuyoView::Load(Engine::ResourceCache& resources)
{
	m_sheet = GameAssets::LoadPuyoSheet(resources);
	return m_sheet && GameAssets::LoadFont(m_font, resources);
}

void PuyoView::Update(float totalTime, bool happy)
{
	m_face = (std::fmod(totalTime, 3.0f) < 0.15f) ? PuyoFace::Blink : PuyoFace::Normal;
	if (happy)
		m_face = PuyoFace::Happy;
}

void PuyoView::Draw(Engine::SpriteRenderer& renderer, const PuyoLogic& logic) const
{
	// 자주 쓰는 것을 지역 참조로 (복사X)
	const Board& board = logic.GetBoard();
	const auto& pair = logic.GetPair();

	// 보드 크기 (픽셀). 배경·미리보기 위치·연쇄 글자 가운데 정렬에 쓴다
	const Vec2 boardSize{ kCell * Board::kWidth, kCell * Board::kHeight };
	const Vec2 boardCenter = m_origin + boardSize * 0.5f;   // 연쇄·게임 오버 글자의 자리

	renderer.DrawRect(MakeRect(m_origin, boardSize), Color{ 0.05f, 0.05f, 0.1f, 1.0f });

	// ■ 람다(lambda): 함수 안에서 만드는 "이름 없는 작은 함수"
	//   [&] = 바깥 변수(renderer, this 의 멤버 등)를 참조로 가져다 쓴다 ("캡처")
	//   (int x, int y, PuyoColor c) = 인자,  { } = 몸통
	//   이 함수 안에서만 쓰는 반복 코드를 멤버 함수로 만들지 않고 짧게 묶을 때 쓴다
	auto drawPuyo = [&](int x, int y, PuyoColor c, PuyoFace face)
		{
			if (c == PuyoColor::None || y < 0)   // 빈 칸, 보드 위쪽 바깥은 안 그림
				return;
			// 칸 번호(int) → 화면 픽셀(Vec2) 변환은 여기 한 곳에서만
			//  kCell * x 는 float * int = float 라서 중괄호 안에서도 축소 변환 에러가 안 난다
			const Vec2 pos = m_origin + Vec2{ kCell * x, kCell * y };
			renderer.DrawSprite(*m_sheet, MakeRect(pos, Vec2{ kCell, kCell }),
				PuyoFrame(face), PuyoTint(c));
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
					drawPuyo(x, y, board.Get(x, y), PuyoFace::Surprised);   // 지워질 뿌요는 놀란 얼굴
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
			renderer.DrawSprite(*m_sheet, MakeRect(pos,                    cell), PuyoFrame(PuyoFace::Normal), PuyoTint(p.child));
			renderer.DrawSprite(*m_sheet, MakeRect(pos + Vec2{ 0, size }, cell), PuyoFrame(PuyoFace::Normal), PuyoTint(p.pivot));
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
		const std::string text = std::format("{} CHAIN!", logic.GetChain());

		// 그림자 → 본문 순서. 2px 어긋난 검은 글자를 먼저 깔면 뿌요 위에서도 읽힌다
		m_font.DrawCentered(renderer, text, boardCenter + Vec2{ 2, 2 }, 1.0f, Color{ 0.0f, 0.0f, 0.0f, 0.7f });
		m_font.DrawCentered(renderer, text, boardCenter, 1.0f, Color{ 1.0f, 0.9f, 0.3f, 1.0f });
	}

	// ---- 게임 오버: 보드를 어둡게 덮고 가운데에 글자 ----
	if (logic.IsGameOver()) {
		renderer.DrawRect(MakeRect(m_origin, boardSize), Color{ 0.0f, 0.0f, 0.0f, 0.6f });

		constexpr std::string_view kText = "GAME OVER";
		m_font.DrawCentered(renderer, kText, boardCenter + Vec2{ 2, 2 }, 1.0f, Color{ 0.0f, 0.0f, 0.0f, 0.7f });
		m_font.DrawCentered(renderer, kText, boardCenter, 1.0f, Color{ 1.0f, 0.35f, 0.35f, 1.0f });
	}
}