#include "Window.h"
#include "Log\Log.h"
#include <windowsx.h>

namespace {
	// 메시지 종류 → 어느 버튼인가. 누름/뗌 메시지가 버튼마다 따로 있다 (L/R/M × DOWN/UP = 6종)
	Engine::MouseButton ToMouseButton(UINT msg) {
		switch (msg) {
		case WM_LBUTTONDOWN: case WM_LBUTTONUP:
			return Engine::MouseButton::Left;
		case WM_RBUTTONDOWN: case WM_RBUTTONUP:
			return Engine::MouseButton::Right;
		default:
			return Engine::MouseButton::Middle;
		}
	}
}

namespace Engine {

	static const wchar_t* kClassName = L"EngineWindowClass";

	Window::~Window() {
		if (m_hwnd)
			DestroyWindow(m_hwnd);
		UnregisterClassW(kClassName, m_hinstance);


		// CoInitializeEx 를 성공했으면 반드시 CoUninitialize 로 짝을 맞춘다 (열었으면 닫는다)
		if (m_comInitialized) CoUninitialize();

	}

	bool Window::Create(const wchar_t* title, int width, int height) {

		// CoInitializeEx: 이 스레드에서 COM 을 사용하겠다고 선언 (WIC 이미지 로더가 COM 이라 필요)
		// COINIT_APARTMENTTHREADED: "COM 객체를 이 스레드 하나에서만 쓴다" 모드. 창(UI)이 있는 스레드의 표준
		HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
		if (Log::Failed(hr, "CoInitializeEx")) return false;
		m_comInitialized = true;


		// 현재 exe 의 인스턴스
		m_hinstance = GetModuleHandleW(nullptr);
		m_width = width;
		m_height = height;

		// 1. 창 클래스 등록
		WNDCLASSEXW wc{}; // 설계도 구조체. {} 로 모든 칸을 0 으로 초기화
		wc.cbSize = sizeof(wc); // 구조체 크기. 버전 확인용이라 반드시 넣어야 함
		wc.style = CS_HREDRAW | CS_VREDRAW; // 가로/세로 크기가 바뀌면 다시 그리기
		wc.lpfnWndProc = WndProc; // 이 창에 메시지가 오면 호출할 함수
		wc.hInstance = m_hinstance; // 이 설계도의 소속 프로그램
		wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); // 창 위 마우스 커서 = 기본 화살표
		wc.lpszClassName = kClassName; // 설계도 이름
		if (!RegisterClassExW(&wc)) // OS 에 등록. 실패하면 0
		{
			// Win32 API 는 HRESULT 가 아니라 "실패 = 0 반환 + 이유는 GetLastError()" 방식
			// HRESULT_FROM_WIN32: Win32 에러 번호 → HRESULT 로 변환 (0x8007xxxx 가 된다)
			//  덕분에 Failed() 하나로 COM·D3D·Win32 에러를 전부 같은 모양으로 남길 수 있다
			//  ※ GetLastError() 는 실패 "직후" 에 불러야 한다. 다른 API 를 한 번이라도 부르면 덮어써진다
			Log::Failed(HRESULT_FROM_WIN32(GetLastError()), "RegisterClassExW");
			return false;
		}

		// 2. 클라이언트 영역이 width x height 가 되도록 창 전체 크기 계산
		DWORD style = WS_OVERLAPPEDWINDOW & ~(WS_THICKFRAME | WS_MAXIMIZEBOX); // 크기 조절 금지
		RECT rc{ 0,0,width,height };
		AdjustWindowRect(&rc, style, FALSE);

		// 3. 창 생성
		m_hwnd = CreateWindowExW(
			0, kClassName, title, style,
			CW_USEDEFAULT, CW_USEDEFAULT,
			rc.right - rc.left, rc.bottom - rc.top,
			nullptr, nullptr, m_hinstance, this);
		if (!m_hwnd)
		{
			Log::Failed(HRESULT_FROM_WIN32(GetLastError()), "CreateWindowExW");
			return false;
		}

		ShowWindow(m_hwnd, SW_SHOW);
		return true;

	}

	bool Window::ProcessMessage() {
		MSG msg;

		// (현재 → 이전 복사는 이제 App 이 Update 마다 m_input.EndUpdate() 로 한다)

		// PeekMessage: 메시지가 없으면 기다리지 않고 바로 돌아옴
		while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
			if (msg.message == WM_QUIT) return false;
			TranslateMessage(&msg);
			DispatchMessageW(&msg); // WndProc 호출
		}
		return true;
	}

	LRESULT CALLBACK Window::WndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
		// ---- 1) 창이 만들어지는 순간: this 를 창에 붙여 둔다 ----
		// WM_NCCREATE: 창 생성 중 가장 먼저 오는 메시지 중 하나 (NC = Non-Client, 테두리 영역)
		// lparam 이 CREATESTRUCTW* 를 가리키고, 그 안 lpCreateParams 가 CreateWindowExW 에 넘긴 this
		// reinterpret_cast: "이 정수/포인터를 다른 포인터 타입으로 그냥 읽어라" (가장 강한 변환. Win32 에선 자주 필요)
		if (msg == WM_NCCREATE) {
			auto* cs = reinterpret_cast<CREATESTRUCTW*>(lparam);
			// GWLP_USERDATA: 창마다 하나씩 있는 "자유 메모 칸" (포인터 1개 크기)
			// LONG_PTR: 포인터를 담을 수 있는 크기의 정수 타입
			SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
		}

		// ---- 2) 메모 칸에서 this 를 꺼낸다 ----
		// WM_NCCREATE 보다 먼저 오는 메시지(WM_GETMINMAXINFO 등)도 있어서 그때는 nullptr → 반드시 검사
		Window* self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
		if (!self)
			return DefWindowProcW(hwnd, msg, wparam, lparam);

		// static 함수지만 "같은 클래스" 안이라 self->m_input 같은 private 멤버에 접근할 수 있다
		// (static 은 this 가 없을 뿐, 접근 권한은 멤버 함수와 같다)
		switch (msg) {
		case WM_KEYDOWN:
			self->m_input.OnKeyDown(wparam);
			return 0;
		case WM_KEYUP:
			self->m_input.OnKeyUp(wparam);
			// Alt, F10 이나 Alt+다른키 는 WM_SYSKEYDOWN / WM_SYSKEYUP 으로 따로 온다 (여기선 안 받음)
			// 그걸 가로채서 return 0 하면 Alt+F4 가 안 먹히니 조심
			return 0;


			// 마우스 좌표는 lParam 하나에 "포장" 되어 온다: 아래 16비트 = x, 위 16비트 = y
			// GET_X_LPARAM 은 그걸 꺼내면서 "부호 있는" 값으로 만든다
			// (캡처 중 커서가 창 왼쪽 밖으로 나가면 x 가 음수. LOWORD 로 꺼내면 65535 같은 엉뚱한 값이 된다)
		case WM_MOUSEMOVE:
			self->m_input.OnMouseMove(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
			return 0;

		case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN:
			// 마우스 캡처: 버튼을 누른 채 창 밖으로 끌고 나가도 마우스 메시지가 계속 이 창으로 온다
			// 없으면 창 밖에서 뗀 UP 메시지를 못 받아서 "계속 누르고 있음" 으로 남는다 (WM_KILLFOCUS 때와 같은 문제)
			SetCapture(hwnd);
			// 누름/뗌 메시지에도 좌표가 들어 있다 → 움직이지 않고 바로 클릭해도 위치가 정확하게
			self->m_input.OnMouseMove(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
			self->m_input.OnMouseDown(ToMouseButton(msg));
			return 0;

		case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP:
			self->m_input.OnMouseMove(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
			self->m_input.OnMouseUp(ToMouseButton(msg));
			// wparam = "지금 눌려 있는 버튼들" 비트 묶음 (MK_LBUTTON 등)
			// 다른 버튼이 아직 눌려 있으면 캡처를 유지하고, 전부 떼었을 때만 놓는다
			if ((wparam & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON)) == 0)
				ReleaseCapture();
			return 0;

		case WM_SETFOCUS:
			self->m_focused = true;
			return 0;

		case WM_KILLFOCUS:
			self->m_focused = false;
			// 키를 누른 채 다른 창으로 Alt+Tab 하면 WM_KEYUP 이 이 창에 오지 않는다
			// → "계속 누르고 있음" 으로 남아서 뿌요가 혼자 계속 움직인다. 포커스를 잃으면 전부 뗀 걸로
			self->m_input.Clear();
			return 0;

		case WM_MOUSEACTIVATE:
			// 다른 창에 있다가 이 창을 클릭해서 돌아올 때 온다. "그 클릭을 어떻게 할까?" 라는 질문
			//  그냥 두면: 돌아오려고 누른 자리에 버튼이 있으면 그대로 눌린다 (PAUSE 의 TITLE 이면 판이 날아간다)
			//  MA_ACTIVATEANDEAT = 창은 활성화하고, 클릭은 "먹어서" 없앤다
			//  게임 화면(HTCLIENT) 위일 때만: 제목 표시줄의 X 버튼까지 먹으면 두 번 눌러야 닫힌다
			if (LOWORD(lparam) == HTCLIENT)
				return MA_ACTIVATEANDEAT;
			break; // 나머지는 맨 아래의 DefWindowProcW(OS 기본 처리) 로

		case WM_SYSCOMMAND:
			// Alt 나 F10 을 누르면 OS 가 "메뉴 조작 모드" 로 들어간다
			//  그동안 DispatchMessageW 가 돌아오지 않아서 게임 루프가 통째로 멈춘다 → 메뉴가 없는 창이니 막는다
			//  & 0xFFF0: 아래 4비트는 OS 가 내부에서 쓰는 값이라, 비교하기 전에 지우라고 문서에 적혀 있다
			//  Alt+F4 는 SC_CLOSE 라는 다른 값 → 그대로 동작한다
			if ((wparam & 0xFFF0) == SC_KEYMENU)
				return 0;
			break; // 최소화·이동·닫기까지 막으면 안 된다 → 꼭 DefWindowProcW 로

		case WM_DESTROY:
			self->m_hwnd = nullptr; // 이미 파괴된 창 → 소멸자에서 DestroyWindow 를 다시 부르지 않게
			// 창이 사라지는 것과 프로그램이 끝나는 것은 별개다
			//  WM_QUIT 을 큐에 넣어야 ProcessMessage 가 false 를 돌려주고 게임 루프가 끝난다
			PostQuitMessage(0);
			return 0;
		}
		return DefWindowProcW(hwnd, msg, wparam, lparam);
	}

	void Window::SetTitle(const wchar_t* title) {
		SetWindowTextW(m_hwnd, title);
	}
}