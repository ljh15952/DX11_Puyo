#pragma once
#include <Windows.h>
#include "Input\Input.h"
/*
윈도우 생성
1. 창 클래스 등록 (RegisterClassExW)
2. 창 생성 (CreateWindowExW)
3. WndProc: OS가 "닫기 버튼 눌림", "키 눌림" 같은 메시지를 보낼 때 호출되는 함수
4. 메시지 루프: 쌓인 메시지를 꺼내서 WndProc로 전달하는 반복문

AdjustWindowRect:
CreateWindow에 800×600을 넣으면 제목 표시줄과 테두리까지 포함해서 800×600
실제로 그림이 그려지는 영역(클라이언트 영역)은 더 작아짐
이 함수로 테두리 크기를 미리 계산해서, 그리는 영역이 정확히 800×600이 되게
*/

namespace Engine {

	class Window {

	public:

		Window() = default; 
		~Window();

		// 창은 하나뿐인 자원이라 복사X
		Window(const Window&) = delete; // 복사 생성자 금지
		Window& operator=(const Window&) = delete; // 복사 대입 금지

		bool Create(const wchar_t* title, int width, int height);

		// 쌓인 메시지를 모두 처리, 종료 요청이 오면 false
		bool ProcessMessage();

		HWND GetHwnd() const { return m_hwnd; }
		int GetWidth() const { return m_width; }
		int GetHeight() const { return m_height; }

		// 창 제목 표시줄 글자를 바꾼다
		void SetTitle(const wchar_t* title);

		// 게임은 읽기만 하므로 const 참조로 빌려준다 (복사 X, 수정 X)
		const Input& GetInput() const { return m_input; }
		// const 오버로드: 이름·인자가 같고 const 만 다른 짝
		// const 인 Window(또는 const 함수 안)에서 부르면 위의 읽기 전용, 아니면 이쪽이 골라진다
		// App 이 EndUpdate 를 부르려고 쓴다 (std::vector 의 operator[] 도 이렇게 2개다)
		Input& GetInput() { return m_input; }

		bool IsFocused() const { return m_focused; } // 키보드 입력을 받고 있는 창인가
		// IsIconic: 최소화됐나? (Win32 의 옛 이름. 최소화하면 "아이콘" 이 되던 시절의 흔적)
		bool IsMinimized() const { return IsIconic(m_hwnd) != FALSE; }


	private:
		// OS 는 Window 객체(this)를 모르므로 인자 4개만 넘겨준다.
		// 멤버 함수는 this 를 숨은 인자로 받아야 하니 안 맞음 → this 가 없는 static 으로 만든다.
		static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

		HWND m_hwnd = nullptr;
		HINSTANCE m_hinstance = nullptr;
		int m_width = 0;
		int m_height = 0;



		// COM 을 켰는지 기억해 두었다가 소멸자에서 짝을 맞춰 끈다
		// (지금은 Window 가 가장 먼저 생성·가장 나중에 파괴되는 객체라 여기에 둔다.
		// 나중에 엔진 전체를 관리하는 App 클래스를 만들면 그쪽으로 옮긴다)
		bool m_comInitialized = false;

		bool m_focused = false; // WM_SETFOCUS / WM_KILLFOCUS 가 바꾼다

		Input m_input; // WndProc 에서 키 메시지를 받아 여기에 기록

	};

}
