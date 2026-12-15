#pragma once
#include <Windows.h> // WPARAM, VK_LEFT 같은 키 코드
#include "Math\MathTypes.h"

namespace Engine {

	// ---------------------------------------------------------------
	// 키보드 입력 상태
	// 키 코드 = "가상 키 코드(Virtual-Key, VK)": Windows 가 키마다 붙인 번호 (0 ~ 255)
	//  VK_LEFT, VK_RIGHT, VK_DOWN, VK_SPACE, VK_ESCAPE ...
	//  문자/숫자 키는 대문자 문자 그대로: 'Z', 'X', '1'   ('z' 소문자는 다른 번호라 안 됨!)
	//  키보드 배치(한국어/일본어)와 상관없이 "물리 키 위치"에 가까운 번호라 게임에 적합
	// ---------------------------------------------------------------

	// Count 관용구: 마지막에 Count 를 두면 그 값이 "항목 개수" 가 된다 (Left=0, Right=1, Middle=2, Count=3)
	// 버튼을 추가해도 배열 크기가 자동으로 따라온다. Count 자체는 버튼이 아니니 인자로 쓰지 않는다
	enum class MouseButton { Left, Right, Middle, Count };

	class Input {

	public:
		// ---- 게임이 쓰는 쪽 (읽기 전용이라 const 함수) ----
		bool IsDown(int vk) const; // 누르고 있는 중
		bool IsPressed(int vk) const; // 이번 프레임에 막 누름
		bool IsReleased(int vk) const; // 이번 프레임에 막 뗌
		// 키 반복: 누른 순간 1번 → 계속 누르고 있으면 delay 초 뒤부터 interval 초마다 true
		//  메뉴 커서·좌우 이동처럼 "꾹 누르면 연속으로" 인 입력용
		//  delay 를 두는 이유: 짧게 톡 친 것이 2칸 움직이지 않게 (한 번 누름과 꾹 누름을 구별)
		bool IsRepeated(int vk, float delay = 0.25f, float interval = 0.05f) const;
		float GetHoldTime(int vk) const; // 누르고 있던 시간(초). 안 누르면 0



		// ---- Window 가 호출하는 쪽 ----
		// 게임 로직 Update 1회가 "끝난 뒤" 에: 현재 → 이전 으로 복사 (App 이 호출)
		// "막 누름" 은 다음 Update 한 번이 볼 때까지 남아 있고, 본 뒤에는 사라진다
		// dt = 방금 끝난 Update 의 시간 → 누르고 있는 키의 시간에 더한다
		void EndUpdate(float dt);
		void OnKeyDown(WPARAM vk);
		void OnKeyUp(WPARAM vk);
		void Clear(); // 모든 키를 뗀 상태로 (창이 포커스를 잃었을 때)

		// ---- 게임이 쓰는 쪽 ----
		Vec2 GetMousePos() const { return m_mousePos; } // 클라이언트 영역 기준 픽셀. 왼쪽 위 = (0, 0)
		Vec2 GetMouseDelta() const { return m_mousePos - m_mousePrevPos; } // 이번 프레임에 움직인 양
		bool IsMouseDown(MouseButton b) const; // 누르고 있는 중
		bool IsMousePressed(MouseButton b) const; // 이번 프레임에 막 누름
		bool IsMouseReleased(MouseButton b) const; // 이번 프레임에 막 뗌

		// ---- Window 가 호출하는 쪽 ----
		void OnMouseMove(int x, int y);
		void OnMouseDown(MouseButton b);
		void OnMouseUp(MouseButton b);

	private:
		static constexpr int kKeyCount = 256; // VK 코드 범위 0 ~ 255

		// bool 배열 256칸. {} = 전부 false 로 초기화
		bool m_current[kKeyCount]{}; // 이번 프레임
		bool m_previous[kKeyCount]{}; // 지난 프레임

		float m_holdTime[kKeyCount]{}; // 키마다 누르고 있던 시간(초). 떼면 0
		float m_lastDt = 0.0f;         // 마지막 EndUpdate 의 dt (IsRepeated 가 "직전 시각" 을 알려고)

		static constexpr int kMouseButtonCount = static_cast<int>(MouseButton::Count);
		
		bool m_mouseCurrent[kMouseButtonCount]{};
		bool m_mousePrevious[kMouseButtonCount]{};
		Vec2 m_mousePos;
		Vec2 m_mousePrevPos;
	};

}