#include "Action.h"
#include <algorithm>   // std::min, std::max

namespace Engine {

	float Action::Step(float dt)
	{
		if (m_done)
			return dt;   // 이미 끝났다 → 시간을 하나도 안 쓴다

		if (!m_started) {
			m_started = true;
			OnStart();
		}
		return OnUpdate(dt);
	}

	// 익명 namespace: 이 cpp 안에서만 보이는 이름 → 밖에서는 만들기 함수로만 쓴다
	namespace {

		// ---- Wait: seconds 초 동안 아무것도 안 한다 ----
		class WaitAction final : public Action {
		public:
			// explicit: Wait 액션을 float 에서 "몰래" 만들지 못하게 (WaitAction w = 0.5f; 금지)
			explicit WaitAction(float seconds) : m_duration(seconds) {}

		protected:
			void OnStart() override { m_elapsed = 0.0f; }

			float OnUpdate(float dt) override
			{
				m_elapsed += dt;
				if (m_elapsed < m_duration)
					return 0.0f;
				Finish();
				return m_elapsed - m_duration;
			}

		private:
			float m_duration;
			float m_elapsed = 0.0f;
		};

		// ---- Call: 함수를 한 번 부르고 바로 끝 (시간을 안 쓴다) ----
		class CallAction final : public Action {
		public:
			explicit CallAction(std::function<void()> func) : m_func(std::move(func)) {}

		protected:
			float OnUpdate(float dt) override
			{
				if (m_func)   // 빈 std::function 을 부르면 예외 → 확인하고 부른다
					m_func();
				Finish();
				return dt;   // 시간을 하나도 안 썼다 → 다음 액션이 같은 틱에 바로 이어진다
			}

		private:
			std::function<void()> m_func;
		};

		// ---- Sequence: 차례로 ----
		class SequenceAction final : public Action {
		public:
			explicit SequenceAction(std::vector<std::unique_ptr<Action>> actions)
				: m_actions(std::move(actions)) {
			}

		protected:
			void OnStart() override
			{
				// Repeat 로 다시 시작할 때를 위해 자식도 전부 처음 상태로
				m_index = 0;
				for (const auto& action : m_actions)
					action->Restart();
			}

			float OnUpdate(float dt) override
			{
				// 앞 액션이 끝나고 남은 시간을 다음 액션에 넘긴다
				//  → 짧은 액션(Call, 짧은 Wait)은 한 틱 안에서 여러 개가 연달아 끝날 수 있다
				while (m_index < m_actions.size()) {
					dt = m_actions[m_index]->Step(dt);
					if (!m_actions[m_index]->IsDone())
						return 0.0f;   // 지금 액션이 아직 진행 중 → 이번 틱 시간은 다 썼다
					++m_index;
				}
				Finish();
				return dt;
			}

		private:
			std::vector<std::unique_ptr<Action>> m_actions;
			size_t m_index = 0;   // 지금 진행 중인 액션 번호
		};

		// ---- Parallel: 동시에 ----
		class ParallelAction final : public Action {
		public:
			explicit ParallelAction(std::vector<std::unique_ptr<Action>> actions)
				: m_actions(std::move(actions)) {
			}

		protected:
			void OnStart() override
			{
				for (const auto& action : m_actions)
					action->Restart();
			}

			float OnUpdate(float dt) override
			{
				bool allDone = true;
				float leftover = dt;   // 이번 틱에 끝난 것들 중 "가장 늦게 끝난 것" 기준 남은 시간
				for (const auto& action : m_actions) {
					if (action->IsDone())
						continue;   // 먼저 끝난 것은 건너뛴다 (끝난 값 그대로 둔다)
					const float left = action->Step(dt);
					if (action->IsDone())
						leftover = std::min(leftover, left);
					else
						allDone = false;
				}
				if (!allDone)
					return 0.0f;
				Finish();
				return leftover;
			}

		private:
			std::vector<std::unique_ptr<Action>> m_actions;
		};

		// ---- Repeat: 같은 액션을 여러 번 ----
		class RepeatAction final : public Action {
		public:
			static constexpr int kForever = -1;

			RepeatAction(std::unique_ptr<Action> action, int count)
				: m_action(std::move(action)), m_count(count) {
			}

		protected:
			void OnStart() override
			{
				m_doneCount = 0;
				m_action->Restart();
			}

			float OnUpdate(float dt) override
			{
				if (m_count == 0) {   // 0 번 = 아무것도 안 하고 끝
					Finish();
					return dt;
				}

				// for (;;) = 조건 없는 반복. 안에서 return 으로 나간다
				//  한 회차가 끝나고 남은 시간으로 다음 회차를 이어서 돌린다
				for (;;) {
					const float before = dt;
					dt = m_action->Step(dt);
					if (!m_action->IsDone())
						return 0.0f;   // 이번 회차 진행 중

					++m_doneCount;
					if (m_count != kForever && m_doneCount >= m_count) {
						Finish();
						return dt;
					}

					m_action->Restart();   // 다음 회차를 처음부터

					// 시간을 전혀 쓰지 않는 액션(Call 하나뿐 등)이면 이번 틱은 여기까지
					//  안 그러면 남은 시간이 줄지 않아서 이 for 가 영원히 돈다 (게임이 멈춘다)
					if (dt >= before)
						return 0.0f;
				}
			}

		private:
			std::unique_ptr<Action> m_action;
			int m_count;
			int m_doneCount = 0;
		};

	}

	std::unique_ptr<Action> Wait(float seconds)
	{
		return std::make_unique<WaitAction>(seconds);
	}

	std::unique_ptr<Action> Call(std::function<void()> func)
	{
		return std::make_unique<CallAction>(std::move(func));
	}

	std::unique_ptr<Action> SequenceOf(std::vector<std::unique_ptr<Action>> actions)
	{
		return std::make_unique<SequenceAction>(std::move(actions));
	}

	std::unique_ptr<Action> ParallelOf(std::vector<std::unique_ptr<Action>> actions)
	{
		return std::make_unique<ParallelAction>(std::move(actions));
	}

	std::unique_ptr<Action> Repeat(std::unique_ptr<Action> action, int count)
	{
		// 음수가 들어와도 kForever(-1) 로 오해되지 않게 0 으로 자른다
		return std::make_unique<RepeatAction>(std::move(action), std::max(count, 0));
	}

	std::unique_ptr<Action> RepeatForever(std::unique_ptr<Action> action)
	{
		return std::make_unique<RepeatAction>(std::move(action), RepeatAction::kForever);
	}

}