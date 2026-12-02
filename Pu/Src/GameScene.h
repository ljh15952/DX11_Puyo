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
		int x = 2;
		int y = 1;
		PuyoColor pivot = PuyoColor::Red;
		PuyoColor child = PuyoColor::Green;
	};

	bool SpawnPair(); // 새 쌍 생성. 놓을 자리가 없으면 false (= 게임 오버)
	bool CanPlace(int x, int y) const; // pivot 을 (x, y) 에 두면 쌍 전체가 들어가는가
	bool IsFree(int x, int y) const; // (x, y) 칸이 비어 있는가
	void LockPair(); // 착지: 쌍을 보드에 써 넣는다
	PuyoColor RandomColor(); // 랜덤 뿌요 색 하나 반환

	Board m_board;
	FallingPair m_pair;
	float m_fallTimer = 0.0f; // 다음 "한 칸 낙하" 까지 쌓이는 시간

	// ■ std::mt19937: 난수 생성기 ("메르센 트위스터" 알고리즘). rand() 보다 품질이 좋고 C++ 표준 권장
	// ■ std::random_device{}(): OS 가 주는 진짜 무작위 값 1개 → 시드(seed: 출발점)로 사용
	// 시드가 같으면 매번 같은 순서가 나온다 (테스트할 때는 일부러 고정 숫자를 넣기도 한다)
	std::mt19937 m_rng{ std::random_device{}() };
};