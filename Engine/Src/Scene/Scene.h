#pragma once
#include <memory> // std::unique_ptr, std::make_unique
#include <utility> // std::forward
#include "Math\MathTypes.h" // Vec2
#include "Action\ActionManager.h" // 멤버로 "값" 을 가지니까 전방 선언으로는 안 된다 (크기를 알아야 한다)

namespace Engine {

	// 전방 선언
	class App;
	class SpriteRenderer;
	class Input;
	class ResourceCache;
	class Audio;
	class SaveData;

	// ---------------------------------------------------------------
	// 씬(화면 하나)의 "약속" + 자식 씬이 쓰는 편의 함수
	//
	// 의존성 주입(dependency injection)
	//   씬이 App 을 "찾으러 가는"(싱글톤) 대신, App 이 씬을 스택에 넣을 때
	//   자기 주소를 m_app 에 "넣어 준다". 씬은 받은 것만 쓴다
	//   → 누가 무엇을 쓰는지가 코드에 드러나고, App 없이는 씬이 돌 수 없다는 사실도 분명해진다
	//
	// 왜 참조(App&)가 아니라 포인터(App*)
	//   참조 멤버는 생성자에서만 묶을 수 있다 → 모든 자식 씬의 생성자가 App& 를 받아야 해서
	//   make_unique<TitleScene>() 처럼 가볍게 만들 수 없다
	//   포인터는 "만든 뒤에" 넣을 수 있다 (생성 → 주입 → OnEnter 순서)
	//   그래서 생성자 안에서는 m_app 이 아직 nullptr → 접근자는 OnEnter 부터 쓴다
	// ---------------------------------------------------------------
	class Scene {
	public:
		virtual ~Scene() = default;

		virtual bool OnEnter() { return true; }
		virtual void Update(float dt) = 0;

		virtual void Draw(SpriteRenderer& renderer) = 0;
		virtual void OnExit() {}

		// 창이 포커스를 잃은 순간 한 번, 맨 위 씬에만 불린다 (Alt+Tab, 최소화, 다른 창 클릭)
		//  순수 가상(= 0)이 아니라 빈 몸통 → 관심 있는 씬만 override 하면 된다
		virtual void OnFocusLost() {}

	protected:
		App& GetApp() const { return *m_app; }
		const Input& GetInput() const;
		ResourceCache& GetResources() const;
		Vec2 GetScreenSize() const;
		float GetTotalTime() const;
		Audio& GetAudio() const;
		SaveData& GetSave() const;

		// 씬 전환을 한 줄로: ChangeScene<ResultScene>(점수, 최대연쇄)
		// Log::Info 와 같은 "가변 인자 템플릿 + 완벽 전달(std::forward)"
		// 받은 인자를 그대로 T 의 생성자로 넘긴다 → make_unique<T>(...) 를 대신 써 주는 셈
		// 템플릿은 쓰는 곳에서 만들어지므로 몸통이 헤더에 있어야 한다
		template <class T, class... Args>
		void ChangeScene(Args&&... args)
		{
			RequestChange(std::make_unique<T>(std::forward<Args>(args)...));
		}

		template <class T, class... Args>
		void PushScene(Args&&... args)
		{
			RequestPush(std::make_unique<T>(std::forward<Args>(args)...));
		}

		void PopScene();
		void Quit();

		// ---- 액션 ----
		// 이 씬의 액션 목록에 넣는다. 진행은 App 이 매 Update "직전" 에 대신 해 준다
		//  → 씬은 맡기기만 하고, m_time 을 더하거나 진행시키는 코드를 쓰지 않는다
		//  Push 로 위에 다른 씬이 얹히면 이 씬의 Update 와 함께 액션도 멈춘다
		void RunAction(std::unique_ptr<Action> action) { m_actions.Run(std::move(action)); }
		void StopAllActions() { m_actions.StopAll(); }

	private:
		// 위 템플릿이 실제로 App 에 전달하는 곳
		void RequestChange(std::unique_ptr<Scene> next);
		void RequestPush(std::unique_ptr<Scene> next);

		// friend: "App 에게만 private 을 열어 준다"
		// m_app 은 App 만 넣을 수 있어야 한다 (자식 씬이 실수로 바꾸지 못하게 private)
		friend class App;
		App* m_app = nullptr;


		// 씬이 사라지면 같이 사라진다 → 액션이 가리키던 씬 멤버보다 오래 살지 않는다
		//  private + friend App: 진행(Update)은 App 만, 씬은 위의 RunAction 으로 넣기만
		ActionManager m_actions;
	};

}