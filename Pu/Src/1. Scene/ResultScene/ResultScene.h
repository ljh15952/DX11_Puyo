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


	// 액션이 바꾸는 값들
	//  double: float 는 약 1677만(2의 24승)을 넘는 정수를 정확히 담지 못한다
	//   → 점수가 아주 크면 카운트업 끝값이 실제 점수와 몇 점 어긋날 수 있다. double 은 int 전부를 정확히 담는다
	double m_shownScore = 0.0;   // 화면에 보이는 점수 (0 → m_score 로 올라간다)
	float m_recordScale = 0.0f;  // NEW RECORD! 글자 배율 (0 = 안 보임)
};