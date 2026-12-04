#include "App.h"
#include "Log\Log.h"

namespace Engine {

	bool App::Init(const wchar_t* title, int width, int height) {

		// 실행 위치 기준 상대 경로. VS 에서 실행하면 작업 디렉터리 = Pu 폴더 → Pu\Logs\game.log
		if (!Log::Init(L"Logs/game.log"))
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

			m_scene->Update(*this, dt);
			m_graphics.BeginFrame(0.0f, 0.0f, 0.0f);
			m_scene->Draw(*this, m_renderer);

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
		// 같은 프레임에 두 번 부르면 마지막 것이 이긴다 (먼저 예약된 씬은 여기서 자동 delete)
		m_nextScene = std::move(next);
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
		if (!m_nextScene)
			return true;

		if (m_scene)
			m_scene->OnExit(*this);

		// 소유권 이동: 이전 씬은 m_scene 에서 밀려나는 순간 unique_ptr 이 자동 delete
		// → 이전 씬의 Texture 들도 이때 같이 해제된다 (소멸자 → ComPtr Release)
		m_scene = std::move(m_nextScene); // m_nextScene 은 다시 nullptr

		if (!m_scene->OnEnter(*this))
		{
			Log::Error("ApplySceneChange() 씬 시작 실패");
			MessageBoxW(nullptr, L"씬 시작 실패", L"Error", MB_OK);
			return false;
		}

		return true;
	}

}