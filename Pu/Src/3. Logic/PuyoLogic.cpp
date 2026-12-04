#include "PuyoLogic.h"
#include <Windows.h>   // OutputDebugStringW (나중에 엔진 Log 로 바꿀 자리)
#include <algorithm>
#include <iterator>
#include <string>

namespace
{
	constexpr int kClearSize = 4; // 몇 개 이상 붙어야 터지는가
	constexpr float kPopDuration = 0.5f; // 터지는 애니메이션 시간 (초)

	constexpr int kColorCount = 4; // 사용할 색 수 (빨·초·파·노). 5 로 하면 보라 추가 → 난이도 ↑
	constexpr float kFallInterval = 0.5f; // 0.5초마다 한 칸
	constexpr float kFastInterval = 0.05f; // ↓ 누르는 중

	constexpr float kSettleInterval = 0.04f; // 내려앉을 때 한 칸에 걸리는 시간 (조작 낙하보다 훨씬 빠르게)

	// 연쇄 보너스. 인덱스 = 연쇄 수 (0 은 안 씀)
	constexpr int kChainBonus[] = { 0, 1, 8, 16, 32, 64, 96, 128, 160, 192, 224, 256 };

	int CalcScore(int cleared, int chain)
	{
		// 표 끝을 넘는 연쇄(12연쇄 이상)는 마지막 값으로
		//  std::size(배열) - 1 = 마지막 인덱스. size 는 size_t 라서 int 로 변환
		int last = static_cast<int>(std::size(kChainBonus)) - 1;
		int index = std::min(chain, last);
		return 10 * cleared * kChainBonus[index];
	}
}

void PuyoLogic::Start()
{
	m_board.Clear();
	m_score = 0;
	m_chain = 0;
	m_gameOver = false;
	m_popping.clear();
	for (auto& p : m_nextQueue)
		p = RandomPair();
	SpawnPair();
	m_phase = Phase::Control;
}

void PuyoLogic::Update(float dt, const PlayerInput& input)
{
	if (m_gameOver)
		return; // 끝났으면 아무것도 안 움직인다

	switch (m_phase)
	{
	case Phase::Control:
		UpdateControl(dt, input);
		break;
	case Phase::Settle:
		UpdateSettle(dt);
		break;
	case Phase::Pop:
		UpdatePop(dt);
		break;
	}
}

void PuyoLogic::LoadTestBoard()
{
	// 착지·연쇄 진행 중에 보드를 바꾸면 m_popping 등 진행 중 상태와 어긋난다 → 조작 중일 때만 허용
	if (m_phase != Phase::Control)
		return;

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

void PuyoLogic::UpdateControl(float dt, const PlayerInput& input)
{
	if (input.left && CanPlace(m_pair.x - 1, m_pair.y, m_pair.rot))
		--m_pair.x;
	if (input.right && CanPlace(m_pair.x + 1, m_pair.y, m_pair.rot))
		++m_pair.x;
	if (input.rotateCW)
		Rotate(+1);
	if (input.rotateCCW)
		Rotate(-1);

	float interval = input.softDrop ? kFastInterval : kFallInterval;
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

void PuyoLogic::UpdateSettle(float dt)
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

		int gained = CalcScore(static_cast<int>(m_popping.size()), m_chain);
		m_score += gained;

		OutputDebugStringW((std::to_wstring(m_chain) + L" 연쇄! +" + std::to_wstring(gained) +
			L"  (합계 " + std::to_wstring(m_score) + L")\n").c_str());

		m_phase = Phase::Pop;
		m_popTimer = 0.0f;
		return;
	}
	m_chain = 0;

	// 더 이상 움직이는 게 없다 = 다 내려앉음 → 다음 쌍
	if (!SpawnPair()) {
		m_gameOver = true; // ChangeScene 대신 표시만
		return;
	}
	m_phase = Phase::Control;
}

void PuyoLogic::UpdatePop(float dt)
{
	m_popTimer += dt;
	if (m_popTimer < kPopDuration)
		return;

	m_board.ClearCells(m_popping);
	m_popping.clear();
	m_phase = Phase::Settle;
	m_settleTimer = 0.0f;
}

bool PuyoLogic::SpawnPair()
{
	m_pair = FallingPair{}; // {} = 멤버 기본값(x=2, y=1)으로 리셋

	// 대기열 맨 앞을 꺼내 쓰고, 한 칸씩 당기고, 맨 뒤에 새로 채운다
	m_pair.pivot = m_nextQueue[0].pivot;
	m_pair.child = m_nextQueue[0].child;
	m_nextQueue[0] = m_nextQueue[1];   // 구조체는 = 로 통째 복사된다
	m_nextQueue[1] = RandomPair();
	m_fallTimer = 0.0f;
	return CanPlace(m_pair.x, m_pair.y, m_pair.rot); // 생성 위치가 비어 있으면 true, 막혀 있으면 false
}

bool PuyoLogic::CanPlace(int x, int y, int rot) const
{
	// pivot 칸 + 그 방향의 child 칸
	return IsFree(x, y) && IsFree(x + FallingPair::kDX[rot], y + FallingPair::kDY[rot]);
}

bool PuyoLogic::IsFree(int x, int y) const
{
	if (x < 0 || x >= Board::kWidth) return false; // 좌우 벽
	if (y >= Board::kHeight) return false; // 바닥
	if (y < 0) return true; // 보드 위쪽 바깥: 회전할 때 child 가 잠깐 나갈 수 있다
	return m_board.Get(x, y) == PuyoColor::None; // 보드 안: 비어 있으면 true
}

void PuyoLogic::LockPair()
{
	m_board.Set(m_pair.x, m_pair.y, m_pair.pivot);
	m_board.Set(m_pair.ChildX(), m_pair.ChildY(), m_pair.child);   // 보드 밖이면 Set 이 무시
}

void PuyoLogic::Rotate(int dir)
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

PuyoColor PuyoLogic::RandomColor()
{
	// uniform_int_distribution(a, b): a 이상 b 이하 정수를 "고르게" 뽑는 규칙
	// rng 는 원재료(큰 난수), distribution 이 원하는 범위로 가공한다
	// rand() % 4 방식은 범위에 따라 특정 값이 더 자주 나오는 치우침이 있어서 이걸 쓴다
	std::uniform_int_distribution<int> distribution(1, kColorCount);
	return static_cast<PuyoColor>(distribution(m_rng)); // int → enum class 는 명시적 변환 필요
}

PuyoLogic::PairColors PuyoLogic::RandomPair()
{
	return PairColors{ RandomColor(), RandomColor() };
}
