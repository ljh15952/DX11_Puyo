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

	constexpr int kClearSize = 4; // 몇 개 이상 붙어야 터지는가
	constexpr float kPopDuration = 0.5f; // 터지는 애니메이션 시간 (초)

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

	constexpr float kSettleInterval = 0.04f; // 내려앉을 때 한 칸에 걸리는 시간 (조작 낙하보다 훨씬 빠르게)
}

bool GameScene::OnEnter(Engine::App& app) {

	if (!m_puyoSheet.Load(app.GetGraphics().GetDevice(), L"Assets/puyo_sheet.png"))
	{
		MessageBoxW(nullptr, L"Assets/puyo_sheet.png 를 읽지 못했습니다", L"Error", MB_OK);
		return false;
	}

	m_board.Clear();
	SpawnPair();

	m_phase = Phase::Control;

	return true;

}

void GameScene::Update(Engine::App& app, float dt)
{
	const auto& input = app.GetInput();

	if (input.IsPressed(VK_ESCAPE))
		app.ChangeScene(std::make_unique<TitleScene>());

	// 3초마다 0.15초 동안 눈 깜빡임
	// std::fmod(a, b): 실수 나머지 (a % b 의 float 버전). t 가 0~3 사이를 반복하게 만든다
	m_face = (std::fmod(app.GetTotalTime(), 3.0f) < 0.15f) ? FaceBlink : FaceNormal;

	if (input.IsDown(VK_SPACE))
		m_face = FaceHappy;

	// enum class 의 값을 모두 case 로 쓰면, 나중에 Phase 를 추가했는데 case 를 빼먹었을 때 컴파일러가 경고해 준다
	switch (m_phase)
	{
	case Phase::Control:
		UpdateControl(app, dt);
		break;
	case Phase::Settle:
		UpdateSettle(app, dt);
		break;
	case Phase::Pop:
		UpdatePop(app, dt);
		break;
	}

}

void GameScene::Draw(Engine::App& /*app*/, Engine::SpriteRenderer& renderer)
{
	renderer.DrawRect(Rect{ kBoardX, kBoardY, kCell * Board::kWidth, kCell * Board::kHeight },
		Color{ 0.05f, 0.05f, 0.1f, 1.0f });

	// ■ 람다(lambda): 함수 안에서 만드는 "이름 없는 작은 함수"
	//   [&] = 바깥 변수(renderer, this 의 멤버 등)를 참조로 가져다 쓴다 ("캡처")
	//   (int x, int y, PuyoColor c) = 인자,  { } = 몸통
	//   이 함수 안에서만 쓰는 반복 코드를 멤버 함수로 만들지 않고 짧게 묶을 때 쓴다
	auto drawPuyo = [&](int x, int y, PuyoColor c, int face)
		{
			if (c == PuyoColor::None || y < 0)   // 빈 칸, 보드 위쪽 바깥은 안 그림
				return;
			renderer.DrawSprite(m_puyoSheet,
				Rect{ kBoardX + kCell * x, kBoardY + kCell * y, kCell, kCell },
				PuyoFrame(face), ToColor(c));
		};

	// (x, y) 가 이번에 지워질 칸인가
	// [&] 캡처로 m_popping 을 본다. 최대 72칸이라 단순 반복으로 충분
	auto isPopping = [&](int x, int y) 
		{
			for (const auto& c : m_popping)
				if (c.x == x && c.y == y)
					return true;
			return false;
		};

	// 깜빡임: 0.1초 주기로 0.05초 보이고 0.05초 숨김
	bool blinkOff = std::fmod(m_popTimer, 0.1f) >= 0.05f;

	for (int y = 0; y < Board::kHeight; ++y) {
		for (int x = 0; x < Board::kWidth; ++x)
		{
			if (isPopping(x, y))
			{
				if (!blinkOff)
					drawPuyo(x, y, m_board.Get(x, y), FaceSurprised);   // 지워질 뿌요는 놀란 얼굴
			}
			else
			{
				drawPuyo(x, y, m_board.Get(x, y), m_face);
			}
		}
	}


	if (m_phase == Phase::Control)
	{
		drawPuyo(m_pair.x, m_pair.y, m_pair.pivot, m_face);
		drawPuyo(m_pair.ChildX(), m_pair.ChildY(), m_pair.child, m_face);
	}
}

bool GameScene::SpawnPair()
{
	m_pair = FallingPair{}; // {} = 멤버 기본값(x=2, y=1)으로 리셋
	m_pair.pivot = RandomColor();
	m_pair.child = RandomColor();
	m_fallTimer = 0.0f;
	return CanPlace(m_pair.x, m_pair.y, m_pair.rot); // 생성 위치가 비어 있으면 true, 막혀 있으면 false
}

bool GameScene::CanPlace(int x, int y, int rot) const
{
	// pivot 칸 + 그 방향의 child 칸
	return IsFree(x, y) && IsFree(x + FallingPair::kDX[rot], y + FallingPair::kDY[rot]);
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
	m_board.Set(m_pair.ChildX(), m_pair.ChildY(), m_pair.child);   // 보드 밖이면 Set 이 무시
}

PuyoColor GameScene::RandomColor()
{
	// uniform_int_distribution(a, b): a 이상 b 이하 정수를 "고르게" 뽑는 규칙
	// rng 는 원재료(큰 난수), distribution 이 원하는 범위로 가공한다
	// rand() % 4 방식은 범위에 따라 특정 값이 더 자주 나오는 치우침이 있어서 이걸 쓴다
	std::uniform_int_distribution<int> distribution(1, kColorCount);
	return static_cast<PuyoColor>(distribution(m_rng)); // int → enum class 는 명시적 변환 필요
}

void GameScene::Rotate(int dir)
{
	// (rot + dir + 4) % 4 : 0~3 을 빙글빙글 돌게 하는 관용구
	// rot=0, dir=-1 이면 (0 - 1) % 4 = -1 ← C++ 의 % 는 음수를 그대로 남긴다! (수학처럼 3 이 되지 않음)
	// 그래서 +4 를 먼저 해서 항상 양수로 만든 뒤 % 4

	int newRot = (m_pair.rot + dir + 4) % 4;

	// 1) 그 자리에서 돌 수 있으면 그대로
	if (CanPlace(m_pair.x, m_pair.y, newRot))
	{
		m_pair.rot = newRot;
		return;
	}

	// 2) 벽 차기: child 가 갈 방향의 "반대쪽" 으로 pivot 을 한 칸 밀어서 다시 시도
	//    오른쪽이 막혔으면 왼쪽으로, 아래가 막혔으면 위로
	int kickX = m_pair.x - FallingPair::kDX[newRot];
	int kickY = m_pair.y - FallingPair::kDY[newRot];
	if (CanPlace(kickX, kickY, newRot))
	{
		m_pair.x = kickX;
		m_pair.y = kickY;
		m_pair.rot = newRot;
		return;
	}

	// 3) 그래도 안 되면 회전 취소 (아무것도 안 바뀜)
}

void GameScene::UpdateControl(Engine::App& app, float dt)
{
	const auto& input = app.GetInput();

#ifdef _DEBUG
	if (input.IsPressed(VK_F1))
		LoadTestBoard();
#endif

	// ← → : 옮길 자리가 비어 있을 때만 이동
	if (input.IsPressed(VK_LEFT) && CanPlace(m_pair.x - 1, m_pair.y, m_pair.rot)) --m_pair.x;
	if (input.IsPressed(VK_RIGHT) && CanPlace(m_pair.x + 1, m_pair.y, m_pair.rot)) ++m_pair.x;

	// 'X' / 'Z': 문자 키는 대문자 문자 그대로가 VK 코드
	if (input.IsPressed('X')) Rotate(+1);
	if (input.IsPressed('Z')) Rotate(-1);

	// ---- 낙하: 픽셀이 아니라 "일정 시간마다 한 칸" ----
	float interval = input.IsDown(VK_DOWN) ? kFastInterval : kFallInterval;
	m_fallTimer += dt;
	if (m_fallTimer >= interval) {
		m_fallTimer = 0.0f;

		if (CanPlace(m_pair.x, m_pair.y + 1, m_pair.rot)) {
			++m_pair.y; // 한 칸 아래로
		}
		else {
			LockPair(); // 막혔으면 착지 → 보드에 기록
			m_phase = Phase::Settle;
			m_settleTimer = 0.0f;
		}
	}
}

void GameScene::UpdateSettle(Engine::App& app, float dt)
{
	m_settleTimer += dt;
	if (m_settleTimer < kSettleInterval)
		return; // 아직 다음 한 칸 시간이 안 됨
	m_settleTimer = 0.0f;

	if (m_board.DropOneStep())
		return; // 뭔가 움직였다 → 아직 내려앉는 중.

	// 다 내려앉음 → 지울 게 있나?
	m_popping = m_board.FindGroupsToClear(kClearSize);
	if (!m_popping.empty()) {
		++m_chain;
		OutputDebugStringW((std::to_wstring(m_chain) + L" 연쇄! (" +
			std::to_wstring(m_popping.size()) + L"개)\n").c_str());
		m_phase = Phase::Pop;
		m_popTimer = 0.0f;
		return;
	}
	m_chain = 0;

	// 더 이상 움직이는 게 없다 = 다 내려앉음 → 다음 쌍
	if (!SpawnPair()) {
		app.ChangeScene(std::make_unique<TitleScene>()); // 게임 오버
		return;
	}
	m_phase = Phase::Control;
}

void GameScene::UpdatePop(Engine::App& /*app*/, float dt)
{
	m_popTimer += dt;
	if (m_popTimer < kPopDuration)
		return;

	m_board.ClearCells(m_popping);
	m_popping.clear();             // ← 추가
	m_phase = Phase::Settle; // ← 추가
	m_settleTimer = 0.0f;
}

void GameScene::LoadTestBoard()
{
	// 빨강을 4열(x=4)에 떨어뜨리면 2연쇄가 되는 배치
	//   y10:  . B B B . .
	//   y11:  B R R R . .
	//  ① 빨강 착지 → R 4개 제거 → ② 위의 B 3개가 내려와 (0,11) 의 B 와 붙어 4개 → 2연쇄
	m_board.Clear();
	m_board.Set(0, 11, PuyoColor::Blue);
	m_board.Set(1, 11, PuyoColor::Red);
	m_board.Set(2, 11, PuyoColor::Red);
	m_board.Set(3, 11, PuyoColor::Red);
	m_board.Set(1, 10, PuyoColor::Blue);
	m_board.Set(2, 10, PuyoColor::Blue);
	m_board.Set(3, 10, PuyoColor::Blue);

	// 조작 중인 쌍을 빨강 2개로 바꿔서 바로 시험할 수 있게
	m_pair.pivot = PuyoColor::Red;
	m_pair.child = PuyoColor::Red;
}
