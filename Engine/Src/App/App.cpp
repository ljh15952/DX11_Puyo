#include "App.h"
#include "Log\Log.h"
#include "Util\Paths.h"
#include "Util\StringUtil.h"
#include "Log\CrashHandler.h"

namespace Engine {

	bool App::Init(const wchar_t* title, int width, int height) {

		m_title = title;   // 로그 폴더 이름에 쓰니까 맨 먼저

		// ① 작업 폴더 정하기
		//  exe 옆에 Assets 가 있으면(Release·배포) 그 폴더를 작업 폴더로
		//   → 더블클릭·바로 가기·다른 폴더에서 실행해도 "Assets/..." 가 exe 옆을 가리킨다
		//  없으면(Debug 를 VS 에서 실행) VS 가 정한 작업 폴더(Pu\) 그대로 → 원본 Assets 를 바로 쓴다
		//   (원본을 쓰니까 그림을 고친 뒤 다시 빌드하지 않아도 바로 반영된다)
		std::error_code ec;
		const std::filesystem::path exeDir = Paths::GetExeDirectory();
		if (!exeDir.empty() && std::filesystem::exists(exeDir / L"Assets", ec))
			std::filesystem::current_path(exeDir, ec);   // 인자 있는 판 = "작업 폴더 바꾸기"

		// ② 로그 폴더
		//  Debug  : 작업 폴더의 Logs (VS 에서 실행하면 Pu\Logs. 지금까지와 같다)
		//  Release: %APPDATA%\<타이틀>\Logs (설치 폴더 Program Files 는 쓰기 금지일 수 있다)
#ifdef _DEBUG
		const std::filesystem::path logDir = L"Logs";
#else
		const std::filesystem::path logDir = Paths::GetAppDataDirectory() / m_title / L"Logs";
#endif
		// 절대 경로로 기억해 둔다: 에러 메시지에 보여 주고, 크래시 덤프도 여기에
		m_logDirectory = std::filesystem::absolute(logDir, ec);
		if (!Log::Init(m_logDirectory))
			OutputDebugStringW(L"로그 파일을 열지 못했습니다\n"); // 파일만 실패. 출력 창 로그는 계속된다
		Log::Info("App::Init {}x{}", width, height);
		Log::Info("작업 폴더: {}", ToUtf8(std::filesystem::current_path(ec).wstring()));   // 인자 없는 판 = "지금 작업 폴더"

		// ③ 이 뒤로 처리되지 않은 예외로 죽으면 덤프 파일(.dmp)을 남긴다
		CrashHandler::Install(m_logDirectory);

		// 저장 데이터: %APPDATA%\<타이틀>\save.ini
		//  타이틀을 폴더 이름으로 쓴다 (나중에 "회사명\게임명" 처럼 따로 받게 바꿔도 좋다)
		//  AppData 를 못 찾으면 빈 경로 → "Puyo\save.ini" = 작업 폴더 기준 상대 경로로라도 저장된다
		//  읽기 실패는 로그만 남기고 계속 (세이브가 깨졌다고 게임이 안 켜지면 곤란)
		m_save.Load(Paths::GetAppDataDirectory() / m_title / L"save.ini");

		if (!m_window.Create(title, width, height)) {
			ShowFatalError(L"창을 만들지 못했습니다");
			return false;
		}

		if (!m_graphics.Init(m_window.GetHwnd(), width, height)) {
			ShowFatalError(L"그래픽(DirectX 11) 초기화에 실패했습니다");
			return false;
		}

		m_resources.Init(m_graphics.GetDevice());

		m_audio.Init();   // 실패해도 무음 모드로 계속 → 반환값으로 막지 않는다

		if (!m_renderer.Init(m_graphics)) {
			ShowFatalError(L"SpriteRenderer 초기화에 실패했습니다");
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

			// 포커스를 "막 잃은" 순간 = 지난 프레임엔 있었고 지금은 없다 (Input 의 IsReleased 와 같은 방법)
			//  WndProc 안에서 바로 부르지 않고 여기서 확인하는 이유:
			//   메시지는 아무 때나 온다. 여기는 씬 교체가 끝난 직후라 "맨 위 씬" 이 확실하고, 밀린 예약도 없다
			const bool focused = m_window.IsFocused();
			if (m_hadFocus && !focused)
				m_scenes.back()->OnFocusLost();
			m_hadFocus = focused;

			m_timer.Tick();
			const float frameDt = m_timer.GetDeltaTime();   // 이번 프레임에 실제로 흐른 시간 

			UpdateFps(frameDt);

			// ■ 고정 타임스텝: 흐른 시간을 "저금통" 에 넣고, 1/60초씩 꺼내 쓰며 로직을 돌린다
			//  144Hz 모니터(프레임 ≒ 0.007초): 대부분 0번, 가끔 1번 → 로직은 여전히 1초에 60번
			//  20fps 로 느려짐(프레임 = 0.05초): 한 프레임에 3번 → 로직은 여전히 1초에 60번
			//  → 화면이 몇 번 그려지든 게임 속도·결과가 같다
			//
			//  "죽음의 나선" 방지: Update 가 1/60초보다 오래 걸리면 빚이 점점 불어나 멈춰 버린다
			//  Timer 가 dt 를 0.1초로 자르므로 한 프레임 최대 6번 → 게임이 "느려질" 뿐 멈추지 않는다
			// 
			// 씬 교체가 예약돼 있으면 돌지 않는다: 곧 사라지거나 멈출 씬의 Update 가 한 번 더 불리기 때문
			//   (남은 몫은 저금통에 그대로 → 다음 프레임에 새 씬이 쓴다)
			//  예전의 "돌고 나서 break" 로는 부족하다: OnFocusLost 의 예약은 while 에 들어오기 "전에" 생긴다
			m_accumulator += frameDt;
			while (m_pendingOp == SceneOp::None && m_accumulator >= kFixedDt) {
				// 입력·로직은 맨 위 씬만 → 아래 GameScene 은 Update 가 안 불려서 "멈춘다"
				//  dt 는 언제나 kFixedDt 라서 씬 코드는 고칠 필요가 없다
				Scene& top = *m_scenes.back();
				// 액션 먼저: 씬의 Update 가 "이번 틱까지 진행된" 값을 보게
				//  m_actions 는 Scene 의 private 이지만 App 은 friend 라서 쓸 수 있다
				top.m_actions.Update(kFixedDt);
				top.Update(kFixedDt);
				m_window.GetInput().EndUpdate(kFixedDt);   // 이번 Update 가 본 "막 누름" 은 소비 완료
				m_accumulator -= kFixedDt;
				++m_updateCount;

			}

			m_audio.Update();   // 다 끝난 효과음 정리 (프레임에 한 번이면 충분)

			// 최소화 중에는 그리지 않고 쉰다
			//  보이지 않는 창의 Present 는 VSync 를 기다리지 않고 바로 돌아올 수 있다
			//   → 루프가 쉬지 않고 돌아서 CPU 를 다 쓴다. Sleep(10) = 0.01초쯤 다른 프로그램에 양보
			if (m_window.IsMinimized()) {
				Sleep(10);
				continue;   // 루프 맨 앞(ProcessMessage)으로 → 창을 되돌리는 메시지는 계속 받는다
			}

			m_graphics.BeginFrame(0.0f, 0.0f, 0.0f);
			// 그리기는 아래 → 위 순서로 전부 (나중에 그린 것이 위에 덮인다 = "화가 알고리즘")
			// const auto& : unique_ptr 를 복사하지 않고(복사 불가) 참조로 본다
			for (const auto& scene : m_scenes)
				scene->Draw(m_renderer);

			m_graphics.EndFrame();

		}

		// 정상 종료 때 못 쓴 것을 마저 저장 (바뀐 게 없으면 아무것도 안 한다)
		//  중요한 기록은 게임 쪽에서 바로 Save() 한다. 이건 안전망
		m_save.Save();

		Log::Info("종료");
		Log::Shutdown();

		return 0;
	}

	void App::ShowFatalError(const wchar_t* what)const {
		Log::Error("{}", ToUtf8(what));   // 로그는 UTF-8, 메시지 창은 UTF-16 → 여기서 바꾼다
		// Release 에서는 로그가 AppData 에 있다 → 어디를 보면 되는지 경로를 같이 보여 준다
		const std::wstring message = std::wstring(what)
			+ L"\n\n자세한 내용은 아래 폴더의 로그를 보세요\n" + m_logDirectory.wstring();
		MessageBoxW(nullptr, message.c_str(), m_title.c_str(), MB_OK | MB_ICONERROR);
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
			// FPS = 화면을 그린 횟수, UPS = 로직을 돌린 횟수. 고정 타임스텝이면 UPS 는 항상 60 근처
			std::wstring text = m_title + L"  FPS: " + std::to_wstring(m_frameCount)
				+ L"  UPS: " + std::to_wstring(m_updateCount);
			m_window.SetTitle(text.c_str());
			m_frameCount = 0;
			m_updateCount = 0;
			m_fpsTimer -= 1.0f; // 0 으로 지우지 않고 1초만 뺀다 → 넘친 자투리가 다음 1초로 이어진다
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
		auto fail = [this] {
			ShowFatalError(L"화면(씬)을 시작하지 못했습니다");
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