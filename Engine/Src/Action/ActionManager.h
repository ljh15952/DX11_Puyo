#pragma once
#include <memory>
#include <vector>
#include "Action\Action.h"   // unique_ptr<Action> 를 담아서 지우려면 Action 의 "완전한 정의" 가 필요하다

namespace Engine {

	// ---------------------------------------------------------------
	// 실행 중인 액션 목록: 넣어 두면 Update 때마다 전부 진행하고, 끝난 것은 치운다
	//  씬마다 하나씩 가지고, App 이 맨 위 씬의 것을 Update 직전에 진행한다
	//
	//  조심할 점: "도는 중에 목록이 바뀌는" 문제
	//   Call 안에서 RunAction 을 부르면, 목록(vector)을 도는 도중에 push_back 이 일어난다
	//   → vector 가 더 큰 메모리로 이사 가면서 지금 돌던 반복자가 엉뚱한 곳을 가리킨다 (크래시)
	//   그래서 도는 중에 들어온 것은 m_pending 에 따로 모았다가, 다 돈 뒤에 합친다
	// ---------------------------------------------------------------
	class ActionManager {
	public:
		void Run(std::unique_ptr<Action> action);
		void Update(float dt);

		// 전부 멈춘다 (값은 멈춘 그 자리 그대로)
		void StopAll();

	private:
		std::vector<std::unique_ptr<Action>> m_actions;
		std::vector<std::unique_ptr<Action>> m_pending;   // Update 도중에 Run 된 것 (다음 Update 부터 진행)
		bool m_updating = false;        // 지금 Update 로 목록을 도는 중인가
		bool m_stopRequested = false;   // 도는 중에 StopAll 이 불렸다 → 다 돈 뒤에 지운다
	};

}