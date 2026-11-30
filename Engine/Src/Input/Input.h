#pragma once
#include <Windows.h> // WPARAM, VK_LEFT 같은 키 코드

namespace Engine {

    // ---------------------------------------------------------------
    // 키보드 입력 상태
    // 키 코드 = "가상 키 코드(Virtual-Key, VK)": Windows 가 키마다 붙인 번호 (0 ~ 255)
    //  VK_LEFT, VK_RIGHT, VK_DOWN, VK_SPACE, VK_ESCAPE ...
    //  문자/숫자 키는 대문자 문자 그대로: 'Z', 'X', '1'   ('z' 소문자는 다른 번호라 안 됨!)
    //  키보드 배치(한국어/일본어)와 상관없이 "물리 키 위치"에 가까운 번호라 게임에 적합
    // ---------------------------------------------------------------

    class Input {

    public:
        // ---- 게임이 쓰는 쪽 (읽기 전용이라 const 함수) ----
        bool IsDown(int vk) const; // 누르고 있는 중
        bool IsPressed(int vk) const; // 이번 프레임에 막 누름
        bool IsReleased(int vk) const; // 이번 프레임에 막 뗌


        // ---- Window 가 호출하는 쪽 ----
        void BeginFrame(); // 메시지 처리 "직전"에: 현재 → 이전 으로 복사
        void OnKeyDown(WPARAM vk);
        void OnKeyUp(WPARAM vk);
        void Clear(); // 모든 키를 뗀 상태로 (창이 포커스를 잃었을 때)

    private:
        static constexpr int kKeyCount = 256; // VK 코드 범위 0 ~ 255

        // bool 배열 256칸. {} = 전부 false 로 초기화
        bool m_current[kKeyCount]{}; // 이번 프레임
        bool m_previous[kKeyCount]{}; // 지난 프레임

    };

}