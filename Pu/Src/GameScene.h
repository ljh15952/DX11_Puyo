#pragma once
#include "Scene\Scene.h"
#include "Texture\Texture.h"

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

	float m_fallY = 0.0f;
	int m_column = 2;
	int m_face = 0;
};