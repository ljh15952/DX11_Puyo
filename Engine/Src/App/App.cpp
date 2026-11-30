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
		// std::move: firstScene 이 들고 있던 소유권을 m_scene 으로 옮긴다
		// 이후 firstScene 은 nullptr (빈 껍데기). = 로 그냥 대입하면 "복사 불가" 컴파일 에러
		m_scene = std::move(firstScene);

		// *m_scene: unique_ptr 이 가리키는 실제 객체 / *this: 나 자신(App) 을 참조로 넘김
		if (!m_scene || !m_scene->OnEnter(*this)) {
			MessageBoxW(nullptr, L"씬 시작 실패", L"Error", MB_OK);
			return -1;
		}

		m_timer.Reset(); // 로딩 시간이 첫 dt 에 섞이지 않게

		while (m_window.ProcessMessage()) {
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

}