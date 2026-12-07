#include "App.h"
#include "Log\Log.h"

namespace Engine {

	bool App::Init(const wchar_t* title, int width, int height) {

		// 실행 위치 기준 상대 경로. VS 에서 실행하면 작업 디렉터리 = Pu 폴더 → Pu\Logs\game.log
		if (!Log::Init(L"Logs"))
			OutputDebugStringW(L"로그 파일을 열지 못했습니다\n"); // 파일만 실패. 출력 창 로그는 계속된다
		Log::Info("App::Init {}x{}", width, height);

		m_title = title;

		if (!m_window.Create(title, width, height)) {
			Log::Error("Window 생성 실패");
			return false;
		}

		if (!m_graphics.Init(m_window.GetHwnd(), width, height)) {
			Log::Error("m_graphics.Init 실패");
			return false;
		}

		m_resources.Init(m_graphics.GetDevice());

		if (!m_renderer.Init(m_graphics)) {
			Log::Error("SpriteRenderer 초기화 실패");
			MessageBoxW(nullptr, L"SpriteRenderer 초기화 실패", L"Error", MB_OK);
			return false;
		}
		return true;
	}

	int App::Run(std::unique_ptr<Scene> firstScene) {
		// 첫 씬도 "예약 → 교체" 같은 경로로 처리
		ChangeScene(std::move(firstScene));
		if (!ApplySceneChange())
			return -1;

		m_timer.Reset(); // 로딩 시간이 첫 dt 에 섞이지 않게

		while (m_window.ProcessMessage()) {
			// 프레임 맨 앞 = 어떤 씬 함수도 실행 중이 아닌 안전한 시점
			if (!ApplySceneChange())
				return -1;

			m_timer.Tick();
			float dt = m_timer.GetDeltaTime();

			UpdateFps(dt);

			// 입력·로직은 맨 위 씬만 → 아래 GameScene 은 Update 가 안 불려서 "멈춘다"
			m_scenes.back()->Update(dt);
			m_graphics.BeginFrame(0.0f, 0.0f, 0.0f);
			// 그리기는 아래 → 위 순서로 전부 (나중에 그린 것이 위에 덮인다 = "화가 알고리즘")
			// const auto& : unique_ptr 를 복사하지 않고(복사 불가) 참조로 본다
			for (const auto& scene : m_scenes)
				scene->Draw(m_renderer);

			m_graphics.EndFrame();

		}

		Log::Info("종료");
		Log::Shutdown();

		return 0;
	}

	void App::Quit() {
		// X 버튼과 같은 경로로 종료
		PostMessageW(m_window.GetHwnd(), WM_CLOSE, 0, 0);
	}

	void App::ChangeScene(std::unique_ptr<Scene> next)
	{
		m_pendingOp = SceneOp::Change;
		m_nextScene = std::move(next);
	}

	void App::PushScene(std::unique_ptr<Scene> next)
	{
		m_pendingOp = SceneOp::Push;
		m_nextScene = std::move(next);
	}

	void App::PopScene()
	{
		m_pendingOp = SceneOp::Pop;
		m_nextScene.reset(); // 같은 프레임에 먼저 예약된 씬이 있었다면 취소 (unique_ptr::reset = delete 후 nullptr)
	}

	void App::UpdateFps(float dt) {
		++m_frameCount;
		m_fpsTimer += dt;
		if (m_fpsTimer >= 1.0f) {
			std::wstring text = m_title + L"  FPS: " + std::to_wstring(m_frameCount);
			m_window.SetTitle(text.c_str());
			m_frameCount = 0;
			m_fpsTimer -= 1.0f;
		}
	}

	bool App::ApplySceneChange()
	{
		// 예약을 지역 변수로 "꺼내고" 칸을 비운다
		// → OnEnter 안에서 또 예약해도 다음 프레임 몫이 될 뿐, 지금 처리 중인 것과 섞이지 않는다
		const SceneOp op = m_pendingOp;
		m_pendingOp = SceneOp::None;
		std::unique_ptr<Scene> next = std::move(m_nextScene);

		if (next) // Pop 이면 nullptr
			next->m_app = this; // friend 라서 private 멤버에 쓸 수 있다. OnEnter 보다 "먼저"

		// 실패 처리가 Push/Change 두 곳에 필요해서 람다로 한 번만 쓴다
		auto fail = [] {
			Log::Error("ApplySceneChange() 씬 시작 실패");
			MessageBoxW(nullptr, L"씬 시작 실패\n자세한 내용은 Logs 폴더의 로그를 보세요", L"Error", MB_OK);
			return false;
			};

		switch (op) {
		case SceneOp::Push:
			// 아래 씬은 OnExit 하지 않는다: 끝난 게 아니라 "멈춘" 것
			if (!next->OnEnter())
				return fail();
			m_scenes.push_back(std::move(next));
			return true;

		case SceneOp::Pop:
			// 마지막 한 장은 못 치운다 (스택이 비면 back() 이 없는 원소를 가리킨다 → 크래시)
			if (m_scenes.size() <= 1) {
				Log::Warn("PopScene: 남은 씬이 하나뿐이라 무시");
				return true;
			}
			m_scenes.back()->OnExit();
			m_scenes.pop_back(); // unique_ptr 가 빠지면서 씬 delete
			m_resources.ReleaseUnused();
			return true;

		case SceneOp::Change:
			// 위에서부터 차례로 OnExit
			// rbegin()/rend() = "역방향 반복자". ++ 하면 뒤(맨 위)에서 앞(맨 아래)으로 간다
			for (auto it = m_scenes.rbegin(); it != m_scenes.rend(); ++it) {
				(*it)->OnExit();
			}

			// 새 씬 시작(이전 씬 살아 있음) → 이전 씬 전부 소멸 → 정리
			if (!next->OnEnter())
				return fail();
			m_scenes.clear();
			m_scenes.push_back(std::move(next));
			m_resources.ReleaseUnused();
			return true;
		}

		return true; // enum 에 없는 값이 들어올 일은 없지만, "모든 경로가 값을 반환" 경고 방지

	}

}