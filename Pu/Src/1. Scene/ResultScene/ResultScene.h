#pragma once
#include "Engine.h"

class ResultScene : public Engine::Scene
{
public:
	// 씬에 데이터를 넘기는 방법 = 생성자 인자
	// make_unique<ResultScene>(점수, 최대연쇄) 의 인자가 그대로 여기로 온다
	//
	// 멤버 초기화 리스트:  ) : m_score(score), m_maxChain(maxChain) {
	// 생성자 본문 { } 이 실행되기 "전에" 멤버를 그 값으로 만든다
	// 본문에서 m_score = score; 로 대입하는 것과 결과는 같지만,
	// const 멤버·참조 멤버는 이 방법으로만 초기화할 수 있다
	ResultScene(int score, int maxChain) : m_score(score), m_maxChain(maxChain) {}

	bool OnEnter() override;
	void Update(float dt) override;
	void Draw(Engine::SpriteRenderer& renderer) override;

private:
	Engine::BitmapFont m_font;
	int m_score;
	int m_maxChain;

	int m_highScore = 0;      // 이번 판까지 포함한 최고 점수
	bool m_newRecord = false; // 이번 판이 최고 점수를 넘었나

	float m_time = 0.0f;

	Engine::Menu m_menu;   // 가로 메뉴 (TITLE / RETRY)
};