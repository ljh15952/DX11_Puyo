#pragma once
#include <array>
#include <random>
#include <vector>
#include "2. Board/Board.h"

// ---------------------------------------------------------------
// 플레이어의 "의도". 키보드가 아니라 "무엇을 하고 싶은가"
//  로직은 키보드를 모른다 → AI·리플레이·2P 패드가 이 구조체만 채우면 같은 로직을 움직인다
//  left/right/rotate 는 "이번 프레임에 막 눌렀다", softDrop 은 "누르고 있다"
// ---------------------------------------------------------------
struct PlayerInput
{
	bool left = false;
	bool right = false;
	bool rotateCW = false;   // 시계 방향
	bool rotateCCW = false;   // 반시계 방향
	bool softDrop = false;
};

// ---------------------------------------------------------------
// 뿌요 규칙(보드·쌍·상태 머신·연쇄·점수·대기열)
// ---------------------------------------------------------------
class PuyoLogic {
public:
	// View 가 읽어야 하므로 public 으로
	enum class Phase {
		Control,
		Settle,
		Pop
	};

	struct FallingPair {
		// 방향별 child 오프셋. 인덱스 = rot (0 위, 1 오른쪽, 2 아래, 3 왼쪽) = 시계 방향 순서
		// static constexpr 배열 멤버: 객체마다가 아니라 "타입에 하나"
		static constexpr int kDX[4] = { 0, 1, 0, -1 };
		static constexpr int kDY[4] = { -1, 0, 1, 0 };

		int x = 2;
		int y = 1;
		int rot = 0; // 0~3
		PuyoColor pivot = PuyoColor::Red;
		PuyoColor child = PuyoColor::Green;

		int ChildX() const { return x + kDX[rot]; }
		int ChildY() const { return y + kDY[rot]; }
	};

	struct PairColors {
		PuyoColor pivot = PuyoColor::None;
		PuyoColor child = PuyoColor::None;
	};

	void Start(); // 새 게임
	void Update(float dt, const PlayerInput& input); // 1 프레임 진행
	void LoadTestBoard(); // 디버그용

	// ---- 읽기 전용 조회: View 가 그릴 때 쓴다 ----
	// const 참조로 반환 → 복사 없이 보여 주기만, 바깥에서 못 고친다
	// ("고칠 수 있는 길은 Update 하나" 로 좁혀 두면 상태가 어디서 바뀌었는지 찾기 쉽다)
	const Board& GetBoard() const { return m_board; }
	const FallingPair& GetPair() const { return m_pair; }
	const std::array<PairColors, 2>& GetNextQueue() const { return m_nextQueue; }
	const std::vector<Cell>& GetPopping() const { return m_popping; }
	Phase GetPhase() const { return m_phase; }
	float GetPopTimer() const { return m_popTimer; }
	int GetScore() const { return m_score; }
	int GetChain() const { return m_chain; }
	bool IsGameOver() const { return m_gameOver; }
	int GetMaxChain() const { return m_maxChain; }

private:
	void UpdateControl(float dt, const PlayerInput& input);
	void UpdateSettle(float dt);
	void UpdatePop(float dt);

	bool SpawnPair();
	bool CanPlace(int x, int y, int rot) const;
	bool IsFree(int x, int y) const;
	void LockPair();
	void Rotate(int dir);
	PuyoColor RandomColor();
	PairColors RandomPair();

	Board m_board;
	FallingPair m_pair;
	std::array<PairColors, 2> m_nextQueue{};
	std::vector<Cell> m_popping;

	Phase m_phase = Phase::Control;
	float m_fallTimer = 0.0f;
	float m_settleTimer = 0.0f;
	float m_popTimer = 0.0f;
	int m_chain = 0;
	int m_score = 0;
	bool m_gameOver = false; // 씬 전환은 로직이 하지 않는다 → "끝났다" 고 표시만 하고 GameScene 이 보고 판단

	std::mt19937 m_rng{ std::random_device{}() };

	int m_maxChain = 0; // 이번 판의 최고 연쇄 (결과 화면용)
};