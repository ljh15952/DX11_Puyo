#include "Input.h"
#include <cstring> // std::memcpy, std::memset

namespace Engine {

	// 범위 밖 번호로 배열을 읽으면 다른 메모리를 읽게 된다(정의되지 않은 동작) → 항상 검사
	//  static: 이 cpp 전용 함수
	static bool IsValid(int vk) {
		return vk >= 0 && vk < 256;
	}

	bool Input::IsDown(int vk) const {
		return IsValid(vk) && m_current[vk];
		//     ↑ && 는 "단락 평가": 왼쪽이 false 면 오른쪽을 아예 실행하지 않는다
	}

	bool Input::IsPressed(int vk) const {
		return IsValid(vk) && m_current[vk] && !m_previous[vk];
	}

	bool Input::IsReleased(int vk) const {
		return IsValid(vk) && !m_current[vk] && m_previous[vk];
	}

	// 시각 t 까지 "반복 시각" 을 몇 번 지났나
	//  반복 시각 = delay, delay + interval, delay + 2×interval, ...
	//  예) delay 0.25, interval 0.05 → t=0.2: 0번, t=0.25: 1번, t=0.31: 2번
	static int CountRepeats(float t, float delay, float interval) {

		// 부동소수점 오차 봐주기: 1/60 을 15번 더하면 딱 0.25 가 아니라 0.2499999 가 될 수 있다
		//  봐주지 않으면 반복 간격이 3틱, 4틱, 3틱 ... 으로 들쭉날쭉해진다
		constexpr float kEpsilon = 1e-4f;
		if (t + kEpsilon < delay)
			return 0;

		// static_cast<int>: 소수점 아래를 버린다 (2.7 → 2)
		return static_cast<int>((t - delay) / interval + kEpsilon) + 1;
	}

	bool Input::IsRepeated(int vk, float delay, float interval) const {

		if (!IsDown(vk))
			return false;
		if (IsPressed(vk))
			return true;   // 누른 순간 1번
		if (interval <= 0.0f)
			return m_holdTime[vk] >= delay;   // 간격 0 = delay 뒤로는 매 Update (0 으로 나누기 방지)

		// 직전 Update 시각 → 지금 사이에 반복 시각을 하나 이상 지나쳤으면 이번에 1번 true
		//  "지금 시각이 반복 시각과 같은가" 로 비교하면 안 된다: 시간은 1/60 씩 뛰어서 딱 맞는 일이 거의 없다
		//  → "지나간 횟수가 늘었나" 로 비교한다 (dt 가 달라져도 정확)
		const float now = m_holdTime[vk];
		const float before = now - m_lastDt;
		return CountRepeats(now, delay, interval) > CountRepeats(before, delay, interval);

	}

	float Input::GetHoldTime(int vk) const {
		return IsValid(vk) ? m_holdTime[vk] : 0.0f;
	}

	void Input::EndUpdate(float dt) {
		// 누르고 있는 키는 시간 +dt, 뗀 키는 0 으로
		//  누른 순간의 Update 에서는 0 → 다음 Update 에서 dt → 그다음 2×dt ...
		for (int vk = 0; vk < kKeyCount; ++vk)
			m_holdTime[vk] = m_current[vk] ? m_holdTime[vk] + dt : 0.0f;
		m_lastDt = dt;

		std::memcpy(m_previous, m_current, sizeof(m_current));
		std::memcpy(m_mousePrevious, m_mouseCurrent, sizeof(m_mouseCurrent));
		m_mousePrevPos = m_mousePos;
	}

	void Input::OnKeyDown(WPARAM vk) {
		// WPARAM 은 64비트 정수 타입 → 배열 번호로 쓰려고 int 로 변환
		// 키를 누르고 있으면 OS 가 WM_KEYDOWN 을 "자동 반복"해서 계속 보낸다
		// 이미 true 인 칸에 또 true 를 넣을 뿐이라 IsPressed 는 처음 한 번만 true → 반복은 자연스럽게 무시된다
		int key = static_cast<int>(vk);
		if (IsValid(key)) m_current[key] = true;
	}

	void Input::OnKeyUp(WPARAM vk) {
		int key = static_cast<int>(vk);
		if (IsValid(key)) m_current[key] = false;
	}

	void Input::Clear() {
		std::memset(m_current, 0, sizeof(m_current));
		std::memset(m_mouseCurrent, 0, sizeof(m_mouseCurrent));
		// 이전 상태도 같이 지운다: 현재만 지우면 "이전 = 누름, 현재 = 뗌" → "막 뗐다" 로 판정된다
		//  (버튼을 누른 채 Alt+Tab 하면 클릭이 완성돼 버린다)
		std::memset(m_previous, 0, sizeof(m_previous));
		std::memset(m_mousePrevious, 0, sizeof(m_mousePrevious));
		std::memset(m_holdTime, 0, sizeof(m_holdTime));   // float 0.0 도 비트가 전부 0 → memset 으로 OK
	}

	// enum class → 배열 번호. enum class 는 int 로 자동 변환되지 않아서 (그게 enum class 의 장점) 명시적으로
	static int ToIndex(MouseButton b) { return static_cast<int>(b); }

	bool Input::IsMouseDown(MouseButton b) const { return m_mouseCurrent[ToIndex(b)]; }
	bool Input::IsMousePressed(MouseButton b) const { return m_mouseCurrent[ToIndex(b)] && !m_mousePrevious[ToIndex(b)]; }
	bool Input::IsMouseReleased(MouseButton b) const { return !m_mouseCurrent[ToIndex(b)] && m_mousePrevious[ToIndex(b)]; }

	void Input::OnMouseMove(int x, int y) { m_mousePos = Vec2{ static_cast<float>(x), static_cast<float>(y) }; }
	void Input::OnMouseDown(MouseButton b) { m_mouseCurrent[ToIndex(b)] = true; }
	void Input::OnMouseUp(MouseButton b) { m_mouseCurrent[ToIndex(b)] = false; }
}

