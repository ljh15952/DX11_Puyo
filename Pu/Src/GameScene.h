#pragma once
#include "Scene\Scene.h"
#include "Texture\Texture.h"
#include "Board.h"
#include <random>

// ---------------------------------------------------------------
// 뿌요 게임 화면
//  class A : public B  = "A 는 B 를 상속한다". B 의 public 은 A 에서도 public
//  ■ override: "부모의 virtual 함수를 덮어쓴다"는 표시.
//   이름·인자를 틀리면(예: float dt 를 double 로) 컴파일 에러로 알려 준다
//   → 없으면 "새 함수"로 취급되어 조용히 안 불린다. 항상 붙일 것
// ---------------------------------------------------------------

class GameScene :public Engine::Scene {
public:
	bool OnEnter(Engine::App& app) override;
	void Update(Engine::App& app, float dt) override;
	void Draw(Engine::App& app, Engine::SpriteRenderer& renderer) override;

private:
	Engine::Texture m_puyoSheet;

	int m_face = 0;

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

		// struct 에도 멤버 함수를 둘 수 있다 (struct 와 class 의 차이는 기본 public 인가뿐)
		// const: 이 함수는 멤버를 바꾸지 않는다 → const FallingPair 에서도 부를 수 있다
		int ChildX() const { return x + kDX[rot]; }
		int ChildY() const { return y + kDY[rot]; }
	};

	bool SpawnPair(); // 새 쌍 생성. 놓을 자리가 없으면 false (= 게임 오버)
	bool CanPlace(int x, int y, int rot) const; // pivot 을 (x, y) 에 두면 쌍 전체가 들어가는가
	bool IsFree(int x, int y) const; // (x, y) 칸이 비어 있는가
	void LockPair(); // 착지: 쌍을 보드에 써 넣는다
	PuyoColor RandomColor(); // 랜덤 뿌요 색 하나 반환
	void Rotate(int dir); // dir = +1 시계, -1 반시계

	Board m_board;
	FallingPair m_pair;
	float m_fallTimer = 0.0f; // 다음 "한 칸 낙하" 까지 쌓이는 시간

	// ■ std::mt19937: 난수 생성기 ("메르센 트위스터" 알고리즘). rand() 보다 품질이 좋고 C++ 표준 권장
	// ■ std::random_device{}(): OS 가 주는 진짜 무작위 값 1개 → 시드(seed: 출발점)로 사용
	// 시드가 같으면 매번 같은 순서가 나온다 (테스트할 때는 일부러 고정 숫자를 넣기도 한다)
	std::mt19937 m_rng{ std::random_device{}() };


	// 지금 게임이 어느 단계인가
	// 클래스 안 enum class → 바깥에서는 GameScene::Phase::Control
	enum class Phase {
		Control, // 쌍을 조작 중
		Settle, // 착지 후 떠 있는 뿌요가 내려앉는 중 (입력 무시)
		Pop,
	};

	// 단계별 Update 를 함수로 분리 → Update 본체는 "어느 단계인가" 로 나눠 주기만 한다
	void UpdateControl(Engine::App& app, float dt);
	void UpdateSettle(Engine::App& app, float dt);

	void UpdatePop(Engine::App& app, float dt);
	void LoadTestBoard(); // 테스트용 보드 세팅
	
	std::vector<Cell> m_popping;      // 이번에 지워질 칸들 (Pop 단계 동안 깜빡임)
	float m_popTimer = 0.0f;
	int   m_chain = 0;             // 지금 몇 연쇄째인가


	Phase m_phase = Phase::Control;
	float m_settleTimer = 0.0f;
};