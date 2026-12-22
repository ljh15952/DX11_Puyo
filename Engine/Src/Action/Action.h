#pragma once
#include <functional>    // std::function
#include <memory>        // std::unique_ptr, std::make_unique
#include <type_traits>   // std::type_identity_t
#include <utility>       // std::move
#include <vector>
#include "Action\Easing.h"

// ---------------------------------------------------------------
// 액션(Action): "시간에 걸쳐 일어나는 일" 하나를 객체로 만든 것 (Cocos 의 Action 과 같은 생각)
//
//  지금까지: m_time 을 직접 더하고, fmod·sin 으로 계산하고, 상태 bool 을 따로 두고 ...
//  액션    : "0.9초 동안 y 를 120 으로, 끝나면 이 함수 호출" 을 한 번 맡기면 엔진이 매 틱 진행해 준다
//
//    RunAction(Engine::Sequence(
//        Engine::Wait(0.2f),                                         // 0.2초 쉬고
//        Engine::TweenTo(&m_y, 120.0f, 0.9f, Engine::Ease::OutBounce),  // 0.9초 동안 m_y → 120
//        Engine::Call([this] { ... })));                              // 끝나면 호출
//
//  트윈(tween) = in-between(사이). 시작값과 끝값 "사이" 를 시간에 따라 채운다
//
//  액션끼리 조립할 수 있다 (액션을 담는 액션)
//   Sequence(a, b, c) : 차례로       Parallel(a, b) : 동시에
//   Repeat(a, 3)      : 3번          RepeatForever(a) : 계속
// ---------------------------------------------------------------

namespace Engine {

	// ---------------------------------------------------------------
	// 모든 액션의 부모
	//
	//  NVI(Non-Virtual Interface) 패턴
	//   밖에서 부르는 Step() 은 가상이 아니다. 자식은 OnStart / OnUpdate 만 덮어쓴다
	//   → "처음 한 번은 OnStart 를 먼저" 같은 공통 순서를 부모가 한 곳에서 지킨다
	//     (자식마다 그걸 직접 챙기게 하면 언젠가 하나는 빠뜨린다)
	// ---------------------------------------------------------------
	class Action {

	public:
		virtual ~Action() = default;   // 부모 포인터(unique_ptr<Action>)로 지우니까 가상 소멸자 필수

		// dt 초만큼 진행하고, 끝났으면 "쓰고 남은 시간" 을 돌려준다 (아직 진행 중이면 0)
		//  예: 0.1초 남은 액션에 dt = 0.25 → 끝나고 0.15 를 돌려준다
		//      → Sequence 가 그 0.15 를 다음 액션에 넘긴다 = 틱 경계에서 시간이 새지 않는다
		float Step(float dt);

		bool IsDone() const { return m_done; }

		// 처음 상태로 되돌린다 → 다음 Step 때 OnStart 부터 다시 (Repeat 가 쓴다)
		void Restart() { m_started = false; m_done = false; }
	protected:
		// 첫 Step 직전에 한 번: 시작값 읽기, 경과 시간 0 으로 등
		virtual void OnStart() {}

		// 실제 진행. 끝났으면 Finish() 를 부르고 남은 시간을 돌려준다
		//  = 0: "순수 가상 함수". 자식이 반드시 만들어야 한다 (Action 혼자는 객체를 못 만든다)
		virtual float OnUpdate(float dt) = 0;

		void Finish() { m_done = true; }

	private:
		bool m_started = false;
		bool m_done = false;

	};

	// ---------------------------------------------------------------
	// 트윈: *target 을 지금 값에서 to 까지 seconds 초 동안 바꾼다
	//
	//  클래스 템플릿: T 자리에 float·double·Vec2 등 무엇이든
	//   조건은 "from + (to - from) * 실수" 계산이 되는 타입 (Vec2 는 MathTypes.h 의 연산자로 된다)
	//  템플릿이라 몸통이 헤더에 있어야 한다 (쓰는 곳에서 T 를 정해 그때 만들어지니까)
	//
	//  final: "이 클래스는 더 이상 상속하지 않는다" → 실수로 상속하면 컴파일 에러
	//
	//  ※ target 은 "빌린 포인터". 액션이 끝나기 전에 target 이 사라지면 안 된다
	//    → 씬의 멤버를 가리키고 씬의 RunAction 으로 돌리면 안전하다
	//      (씬이 사라질 때 그 씬의 액션도 같이 사라진다)
	// ---------------------------------------------------------------
	template<class T>
	class TweenAction final : public Action {
	public:
		TweenAction(T* target, T to, float seconds, Ease::Func ease)
			: m_target(target), m_to(to), m_duration(seconds)
			, m_ease(ease ? ease : Ease::Linear) {
		}   // nullptr 를 넘겨도 죽지 않게 Linear 로

	protected:
		void OnStart() override
		{
			// 시작값은 "만들 때" 가 아니라 "시작할 때" 읽는다
			//  Sequence 안에서 앞 액션이 값을 바꿔 놓았을 수 있다 → 그 바뀐 값에서 출발해야 이어진다
			m_from = *m_target;
			m_elapsed = 0.0f;
		}

		float OnUpdate(float dt) override
		{
			m_elapsed += dt;
			if (m_elapsed >= m_duration) {
				// 끝은 계산하지 않고 목표값을 그대로 넣는다
				//  from + (to - from) * 1.0f 은 실수 오차로 119.99999 같은 값이 될 수 있다
				*m_target = m_to;
				Finish();
				return m_elapsed - m_duration;   // 넘친 만큼 = 쓰고 남은 시간
			}
			// 여기까지 왔으면 m_elapsed < m_duration → m_duration > 0 이라 0 으로 나눌 일이 없다
			const float t = m_elapsed / m_duration;   // 진행률 0 ~ 1
			*m_target = m_from + (m_to - m_from) * m_ease(t);
			return 0.0f;
		}

	private:
		T* m_target;
		T m_from{};
		T m_to;
		float m_duration;
		float m_elapsed = 0.0f;
		Ease::Func m_ease;

	};

	// ---------------------------------------------------------------
	// 액션 만들기 함수들
	//  씬에서는 클래스 이름 대신 이것만 쓴다: Engine::TweenTo(...), Engine::Wait(...)
	//  Wait·Call·Sequence 등의 "클래스" 는 Action.cpp 안에 숨겨 두었다
	//  → 쓰는 쪽은 함수 이름만 알면 되고, 내부를 고쳐도 이 헤더는 그대로다
	// ---------------------------------------------------------------

	// std::type_identity_t<T>: "이 인자로는 T 를 추론하지 마라"
	//  T 는 target(float*) 에서만 정해진다 → to 에 1 (int) 이나 m_score (int) 를 넣어도
	//  "T 가 float 인지 int 인지 모르겠다" 에러 없이 T 로 변환돼서 들어간다
	template <class T>
	std::unique_ptr<Action> TweenTo(T* target, std::type_identity_t<T> to, float seconds,
		Ease::Func ease = Ease::Linear)
	{
		return std::make_unique<TweenAction<T>>(target, to, seconds, ease);
	}

	std::unique_ptr<Action> Wait(float seconds);                // seconds 초 동안 아무것도 안 한다
	std::unique_ptr<Action> Call(std::function<void()> func);   // func 를 한 번 부르고 바로 끝

	// 목록으로 받는 판: 개수가 실행 중에 정해질 때 (if 로 넣었다 뺐다 하며 vector 를 채워서)
	std::unique_ptr<Action> SequenceOf(std::vector<std::unique_ptr<Action>> actions);
	std::unique_ptr<Action> ParallelOf(std::vector<std::unique_ptr<Action>> actions);

	std::unique_ptr<Action> Repeat(std::unique_ptr<Action> action, int count);   // count 번 (0 이하 = 안 함)
	std::unique_ptr<Action> RepeatForever(std::unique_ptr<Action> action);

	// 인자 여러 개를 vector 하나로 모은다 (아래 Sequence / Parallel 이 쓴다)
	//  가변 인자 템플릿: Actions... = "타입 여러 개", actions... = "값 여러 개" (Log::Info 와 같은 문법)
	//  인자는 값으로 받는다: Engine::Wait(...) 가 돌려준 임시 unique_ptr 이 그대로 "이동" 해 들어온다
	template <class... Actions>
	std::vector<std::unique_ptr<Action>> MakeActionList(Actions... actions)
	{
		std::vector<std::unique_ptr<Action>> list;
		list.reserve(sizeof...(actions));   // sizeof...(팩) = 인자 개수 (컴파일 때 정해진다)

		// 접기 식(fold expression, C++17): ( 식 , ... ) 은 인자마다 "식" 을 펼쳐서 쉼표로 잇는다
		//  인자가 a, b, c 면 → list.push_back(std::move(a)), list.push_back(std::move(b)), list.push_back(std::move(c));
		//  unique_ptr 는 복사가 안 되니 std::move 로 소유권을 vector 로 옮긴다
		(list.push_back(std::move(actions)), ...);
		return list;
	}

	// 차례로: 앞 액션이 끝나면 다음 액션 (남은 시간도 넘겨준다)
	template <class... Actions>
	std::unique_ptr<Action> Sequence(Actions... actions)
	{
		return SequenceOf(MakeActionList(std::move(actions)...));   // actions... 를 하나씩 std::move 해서 펼친다
	}

	// 동시에: 전부 함께 진행하고, 가장 늦은 것이 끝나면 끝
	template <class... Actions>
	std::unique_ptr<Action> Parallel(Actions... actions)
	{
		return ParallelOf(MakeActionList(std::move(actions)...));
	}

}