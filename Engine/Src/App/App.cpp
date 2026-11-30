#include "App.h"

namespace Engine {

	bool App::Init(const wchar_t* title, int width, int height) {
		m_title = title;

		if (!m_window.Create(title, width, height))
			return false;

		if (!m_graphics.Init(m_window.GetHwnd(), width, height))
			return false;

		if (!m_renderer.Init(m_graphics)) {
			MessageBoxW(nullptr, L"SpriteRenderer 초기화 실패 (출력 창의 셰이더 에러 확인)", L"Error", MB_OK);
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
			MessageBoxW(nullptr, L"씬 시작 실패", L"Error", MB_OK);
			return false;
		}

		return true;
	}

}