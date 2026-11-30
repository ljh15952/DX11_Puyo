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

	void Input::BeginFrame() {
		std::memcpy(m_previous, m_current, sizeof(m_current));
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
	}

}

