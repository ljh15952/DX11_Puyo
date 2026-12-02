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

	// PuyoColor → 그릴 색. 배열 순서를 enum 순서(None, Red, Green, Blue, Yellow, Purple)와 똑같이 맞춘다
	constexpr Color kPuyoColors[] = {
		Color{0,0,0,0},  // None
		kPuyoRed, kPuyoGreen, kPuyoBlue, kPuyoYellow, kPuyoPurple,
	};
	Color ToColor(PuyoColor c) {
		return kPuyoColors[static_cast<int>(c)]; // enum class → int 는 명시적 변환이 필요
	}
	constexpr int kColorCount = 4; // 사용할 색 수 (빨·초·파·노). 5 로 하면 보라 추가 → 난이도 ↑
	constexpr float kFallInterval = 0.5f; // 0.5초마다 한 칸
	constexpr float kFastInterval = 0.05f; // ↓ 누르는 중
}

bool GameScene::OnEnter(Engine::App& app) {

	if (!m_puyoSheet.Load(app.GetGraphics().GetDevice(), L"Assets/puyo_sheet.png"))
	{
		MessageBoxW(nullptr, L"Assets/puyo_sheet.png 를 읽지 못했습니다", L"Error", MB_OK);
		return false;
	}

	m_board.Clear();
	SpawnPair();

	return true;

}

void GameScene::Update(Engine::App& app, float dt)
{
	const auto& input = app.GetInput();

	if (input.IsPressed(VK_ESCAPE))
		app.ChangeScene(std::make_unique<TitleScene>());

	// ← → : 옮길 자리가 비어 있을 때만 이동
	if (input.IsPressed(VK_LEFT) && CanPlace(m_pair.x - 1, m_pair.y)) --m_pair.x;
	if (input.IsPressed(VK_RIGHT) && CanPlace(m_pair.x + 1, m_pair.y)) ++m_pair.x;

	// ---- 낙하: 픽셀이 아니라 "일정 시간마다 한 칸" ----
	float interval = input.IsDown(VK_DOWN) ? kFastInterval : kFallInterval;
	m_fallTimer += dt;
	if (m_fallTimer >= interval) {
		m_fallTimer = 0.0f;

		if (CanPlace(m_pair.x, m_pair.y + 1)) {
			++m_pair.y; // 한 칸 아래로
		}
		else {
			LockPair(); // 막혔으면 착지 → 보드에 기록
			if (!SpawnPair()) {
				// 생성 위치가 이미 막힘 = 게임 오버 → 일단 타이틀로 (결과 화면은 나중에)
				app.ChangeScene(std::make_unique<TitleScene>());
				return; // 이 프레임의 나머지 처리는 하지 않는다
			}
		}
	}


	// 3초마다 0.15초 동안 눈 깜빡임
	// std::fmod(a, b): 실수 나머지 (a % b 의 float 버전). t 가 0~3 사이를 반복하게 만든다
	m_face = (std::fmod(app.GetTotalTime(), 3.0f) < 0.15f) ? FaceBlink : FaceNormal;

	if (input.IsDown(VK_SPACE))
		m_face = FaceHappy;

}

void GameScene::Draw(Engine::App& /*app*/, Engine::SpriteRenderer& renderer)
{
	renderer.DrawRect(Rect{ kBoardX, kBoardY, kCell * Board::kWidth, kCell * Board::kHeight },
		Color{ 0.05f, 0.05f, 0.1f, 1.0f });

	// ■ 람다(lambda): 함수 안에서 만드는 "이름 없는 작은 함수"
	//   [&] = 바깥 변수(renderer, this 의 멤버 등)를 참조로 가져다 쓴다 ("캡처")
	//   (int x, int y, PuyoColor c) = 인자,  { } = 몸통
	//   이 함수 안에서만 쓰는 반복 코드를 멤버 함수로 만들지 않고 짧게 묶을 때 쓴다
	auto drawPuyo = [&](int x, int y, PuyoColor c)
		{
			if (c == PuyoColor::None || y < 0)   // 빈 칸, 보드 위쪽 바깥은 안 그림
				return;
			renderer.DrawSprite(m_puyoSheet,
				Rect{ kBoardX + kCell * x, kBoardY + kCell * y, kCell, kCell },
				PuyoFrame(m_face), ToColor(c));
		};

	// 1) 보드에 쌓인 뿌요
	for (int y = 0; y < Board::kHeight; ++y)
		for (int x = 0; x < Board::kWidth; ++x)
			drawPuyo(x, y, m_board.Get(x, y));

	// 2) 조작 중인 쌍 (보드 위에 겹쳐 그리기 → 나중에 그려야 위에 보인다)
	drawPuyo(m_pair.x, m_pair.y, m_pair.pivot);
	drawPuyo(m_pair.x, m_pair.y - 1, m_pair.child);
}

bool GameScene::SpawnPair()
{
	m_pair = FallingPair{}; // {} = 멤버 기본값(x=2, y=1)으로 리셋
	m_pair.pivot = RandomColor();
	m_pair.child = RandomColor();
	m_fallTimer = 0.0f;
	return CanPlace(m_pair.x, m_pair.y); // 생성 위치가 비어 있으면 true, 막혀 있으면 false
}

bool GameScene::CanPlace(int x, int y) const
{
	// pivot 칸과 child 칸(바로 위) 둘 다 비어야 한다
	return IsFree(x, y) && IsFree(x, y - 1);
}

bool GameScene::IsFree(int x, int y) const
{
	if (x < 0 || x >= Board::kWidth) return false; // 좌우 벽
	if (y >= Board::kHeight) return false; // 바닥
	if (y < 0) return true; // 보드 위쪽 바깥: 회전할 때 child 가 잠깐 나갈 수 있다
	return m_board.Get(x, y) == PuyoColor::None; // 보드 안: 비어 있으면 true
}

void GameScene::LockPair()
{
	m_board.Set(m_pair.x, m_pair.y, m_pair.pivot);
	m_board.Set(m_pair.x, m_pair.y - 1, m_pair.child); // 보드 밖(y = -1)이면 Set 이 무시 → 사라짐
}

PuyoColor GameScene::RandomColor()
{
	// uniform_int_distribution(a, b): a 이상 b 이하 정수를 "고르게" 뽑는 규칙
	// rng 는 원재료(큰 난수), distribution 이 원하는 범위로 가공한다
	// rand() % 4 방식은 범위에 따라 특정 값이 더 자주 나오는 치우침이 있어서 이걸 쓴다
	std::uniform_int_distribution<int> distribution(1, kColorCount);
	return static_cast<PuyoColor>(distribution(m_rng)); // int → enum class 는 명시적 변환 필요
}
