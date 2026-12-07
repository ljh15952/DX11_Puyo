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

		// 예약 칸에서 먼저 "꺼낸다" (소유권을 지역 변수로 이동 → m_nextScene 은 nullptr)
		// OnEnter 안에서 ChangeScene 을 불러도 m_nextScene 에 "다음 예약" 으로 들어갈 뿐,
		// 지금 시작 중인 씬(next)은 안전하다. 그 예약은 다음 프레임 맨 앞에서 처리된다
		std::unique_ptr<Scene> next = std::move(m_nextScene);

		// ① 이전 씬이 살아 있는 동안 새 씬 시작 (공유 텍스처 재로드 방지)
		if (!next->OnEnter(*this)) {
			Log::Error("ApplySceneChange() 씬 시작 실패");
			MessageBoxW(nullptr, L"씬 시작 실패\n자세한 내용은 Logs 폴더의 로그를 보세요", L"Error", MB_OK);
			return false;
		}
		// ② 교체: 이전 씬 소멸 → 이전 씬이 들고 있던 shared_ptr 들의 카운트 -1
		m_scene = std::move(next); // m_nextScene 은 다시 nullptr

		// ③ 이제 아무도 안 쓰는 것만 정리
		m_resources.ReleaseUnused();
		return true;
	}

}