#pragma once
#include <memory>    // std::unique_ptr
#include <string>
#include <filesystem> // std::filesystem::path (m_logDirectory)
//  SaveData.h 를 거쳐서도 들어오지만, 이 파일이 "직접 쓰는 타입" 은 직접 include 한다
//  → 나중에 SaveData.h 가 <filesystem> 을 안 쓰게 바뀌어도 여기가 깨지지 않는다
#include "Window\Window.h"
#include "Graphics\Graphics.h"
#include "Timer\Timer.h"
#include "Sprite\SpriteRenderer.h"
#include "Scene\Scene.h"
#include "Resource\ResourceCache.h"
#include <vector>
#include "Audio\Audio.h"
#include "Save\SaveData.h"

namespace Engine {

	// ---------------------------------------------------------------
	// 엔진 본체: 엔진 부품을 모두 소유하고 게임 루프를 돈다
	//  게임은 App 을 만들고 첫 씬을 넘기기만 하면 된다
	// ---------------------------------------------------------------
	class App {

	public:
		App() = default;
		App(const App&) = delete;
		App& operator=(const App&) = delete;

		bool Init(const wchar_t* title, int width, int height);

		// std::unique_ptr<Scene>: "혼자 소유하는" 스마트 포인터
		// new 로 만든 객체를 들고 있다가, 자기가 사라질 때 자동으로 delete 해 준다 (ComPtr 의 일반 C++ 버전)
		// 복사 불가(소유자는 한 명) → 넘길 때는 std::move 로 "소유권을 이전"한다
		// 반환값 = 프로그램 종료 코드 (wWinMain 이 그대로 return)
		int Run(std::unique_ptr<Scene> firstScene);

		void Quit();

		// 씬 교체 "예약" 3종. 실제 처리는 다음 프레임 맨 앞 (같은 프레임에 여러 번 부르면 마지막 것이 이긴다)
		void ChangeScene(std::unique_ptr<Scene> next); // 스택을 전부 비우고 이 씬 하나로
		void PushScene(std::unique_ptr<Scene> next); // 맨 위에 얹기. 아래 씬은 멈춘 채 그려진다
		void PopScene(); // 맨 위 씬 치우기 → 아래 씬이 다시 움직인다

		// ---- 씬이 쓰는 엔진 기능 ----
		const Input& GetInput() const { return m_window.GetInput(); }
		Graphics& GetGraphics() { return m_graphics; }
		float GetTotalTime() const { return m_timer.GetTotalTime(); }
		int GetWidth()  const { return m_window.GetWidth(); }
		int GetHeight() const { return m_window.GetHeight(); }

		ResourceCache& GetResources() { return m_resources; }

		Audio& GetAudio() { return m_audio; }

		SaveData& GetSave() { return m_save; }

	private:
		void UpdateFps(float dt);
		
		// 게임을 계속할 수 없는 실패: 로그 + 메시지 창 (로그 폴더 위치도 같이 보여 준다)
		void ShowFatalError(const wchar_t* what) const;

		// 멤버는 선언 순서대로 생성, 역순으로 소멸
		// main 에서 지역 변수 순서로 지키던 규칙을 이제 멤버 순서로 지킨다
		// window → graphics → renderer → resources → timer → scene 순으로 만들고,
		// 소멸은 scene → resources(텍스처) → ... → graphics → window 순
		Window m_window;
		Graphics m_graphics;
		SpriteRenderer m_renderer;
		ResourceCache m_resources;
		Timer m_timer;

		Audio m_audio;   // 소멸은 거꾸로 → 씬들이 먼저 사라진 뒤 Audio 가 남은 보이스를 정리

		SaveData m_save;

		std::wstring m_title;
		float m_fpsTimer = 0.0f;
		int m_frameCount = 0;

		std::filesystem::path m_logDirectory;   // 로그·크래시 덤프 폴더 (절대 경로)

		int m_updateCount = 0; // 1초 동안 Update 가 몇 번 돌았나 (UPS = Updates Per Second)

		// ---- 고정 타임스텝 ----
		// static constexpr 멤버: 객체마다 따로 갖지 않는 "클래스 공용 상수"
		static constexpr float kFixedDt = 1.0f / 60.0f;   // 로직 1회 = 1/60초 (화면 주사율과 무관하게 항상 이 간격)
		
		bool m_hadFocus = false;      // 지난 프레임에 포커스가 있었나 ("막 잃은 순간" 을 찾으려고)
		
		float m_accumulator = 0.0f;   // 아직 로직으로 "소화" 하지 못한 시간 (초)

		bool ApplySceneChange(); // 예약된 씬이 있으면 교체. OnEnter 실패 시 false

		// 씬 스택: vector 의 back() 이 "맨 위" = 지금 입력을 받는 씬
		// [0] GameScene  ← 멈춤 (Draw 만)
		// [1] PauseScene ← 맨 위 (Update + Draw)
		std::vector<std::unique_ptr<Scene>> m_scenes;

		// 클래스 안에 선언한 enum class: App 안에서만 쓰는 이름이라 밖을 더럽히지 않는다
		enum class SceneOp { None, Change, Push, Pop };
		SceneOp m_pendingOp = SceneOp::None; // 예약된 동작
		std::unique_ptr<Scene> m_nextScene; // Change/Push 할 씬 (Pop 이면 nullptr)
	};



}