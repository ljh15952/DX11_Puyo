#include "ActionManager.h"

namespace Engine {

	void ActionManager::Run(std::unique_ptr<Action> action)
	{
		if (!action)
			return;

		if (m_updating)
			m_pending.push_back(std::move(action));   // 도는 중 → 대기열에
		else
			m_actions.push_back(std::move(action));
	}

	void ActionManager::Update(float dt)
	{
		m_updating = true;
		for (const auto& action : m_actions) {
			action->Step(dt);   // 남은 시간은 여기서는 쓸 데가 없다 (Sequence 안에서만 의미가 있다)
			if (m_stopRequested)
				break;          // Call 안에서 StopAll 이 불렸다 → 나머지는 진행하지 않는다
		}
		m_updating = false;

		if (m_stopRequested) {
			// 도는 중에 바로 clear 하면 "지금 실행 중인 액션(StopAll 을 부른 Call)" 이 자기 자신을 지우게 된다
			//  → 함수가 아직 안 끝났는데 그 객체가 사라진다. 그래서 다 돈 지금 지운다
			m_actions.clear();
			m_stopRequested = false;
		}
		else {
			// std::erase_if (C++20): 조건이 참인 원소를 전부 지운다
			//  예전 방식 erase(remove_if(...), end()) 를 한 줄로
			std::erase_if(m_actions, [](const std::unique_ptr<Action>& action) { return action->IsDone(); });
		}

		// 도는 중에 들어온 것을 합류 (이번 틱에는 안 돌고 다음 Update 부터)
		for (auto& action : m_pending)
			m_actions.push_back(std::move(action));
		m_pending.clear();
	}

	void ActionManager::StopAll()
	{
		m_pending.clear();   // 대기열은 아직 안 돌고 있으니 바로 지워도 안전하다

		if (m_updating)
			m_stopRequested = true;   // 도는 중이면 Update 끝에서 지운다
		else
			m_actions.clear();
	}

}