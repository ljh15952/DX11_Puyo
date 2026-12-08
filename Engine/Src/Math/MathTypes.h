#pragma once
#include <cmath>

namespace Engine {

    // ---------------------------------------------------------------
    // 엔진 공용 기본 타입
    //  struct: 멤버가 기본 public 인 class. "데이터 묶음"에는 struct 를 쓰는 관례
    //  = 0.0f 같은 "멤버 기본값": Rect r; 처럼 값 없이 만들어도 쓰레기값이 아니라 0 이 들어간다
    //  Rect{ 10, 20, 40, 40 } 처럼 중괄호로 멤버 순서대로 채울 수 있다 ("집합체 초기화")
    // ---------------------------------------------------------------

    // 사각형: 왼쪽 위 (x, y) + 크기. 화면 좌표(픽셀)에도, 시트 영역(픽셀)에도, UV(0~1)에도 쓴다
    struct Rect {
        float x = 0.0f;
        float y = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
    };

    // 색: 각 0.0 ~ 1.0. 기본값 = 흰색 불투명
    struct Color {
        float r = 1.0f;
        float g = 1.0f;
        float b = 1.0f;
        float a = 1.0f;
    };

    // 자주 쓰는 색 상수
    // namespace Colors 로 묶어서 Colors::White 처럼 쓴다 (이름 충돌 방지 + 어디 소속인지 명확)
    // inline constexpr: 헤더에 둔 상수가 여러 cpp 에서 include 돼도 링크 에러가 나지 않게 (SpriteShader.h 와 같은 이유)
    // 엔진에는 범용 색만 둔다. "뿌요 빨강" 같은 게임 전용 색은 게임(Pu) 쪽에 둔다
    namespace Colors
    {
        inline constexpr Color White{ 1.0f, 1.0f, 1.0f, 1.0f };
        inline constexpr Color Black{ 0.0f, 0.0f, 0.0f, 1.0f };
    }

    // ---------------------------------------------------------------
    // 2D 벡터: "위치" 도 되고 "이동량(속도)" 도 되고 "크기" 도 된다
    // 생성자를 만들지 않는다 → 집합체(aggregate) 유지
    // Vec2{ 10, 20 } 같은 중괄호 초기화, { .x = 10 } 지정 초기화가 그대로 된다
    // (생성자를 하나라도 쓰면 집합체가 아니게 되어 이것들이 막힌다)
    // ---------------------------------------------------------------
    struct Vec2
    {
        float x = 0.0f;
        float y = 0.0f;
    };
    constexpr Vec2 operator+(Vec2 a, Vec2 b) { return Vec2{ a.x + b.x, a.y + b.y }; }
    constexpr Vec2 operator-(Vec2 a, Vec2 b) { return Vec2{ a.x - b.x, a.y - b.y }; }
    constexpr Vec2 operator*(Vec2 v, float s) { return Vec2{ v.x * s, v.y * s }; }
    constexpr Vec2 operator*(float s, Vec2 v) { return v * s; }   // 2 * v 도 되게 (멤버 함수로는 이 순서를 못 만든다 → 그래서 자유 함수로)
    constexpr Vec2& operator+=(Vec2& a, Vec2 b) { a.x += b.x; a.y += b.y; return a; }
    constexpr Vec2& operator-=(Vec2& a, Vec2 b) { a.x -= b.x; a.y -= b.y; return a; }
    inline float Length(Vec2 v) { return std::sqrt(v.x * v.x + v.y * v.y); }
    constexpr Rect MakeRect(Vec2 pos, Vec2 size) { return Rect{ pos.x, pos.y, size.x, size.y }; }

    // 점 p 가 사각형 r 안인가 ("히트 테스트")
    // 왼쪽·위 경계는 포함(>=), 오른쪽·아래 경계는 제외(<) = "반열린 구간" [x, x+w)
    // → 메뉴 항목처럼 딱 붙은 사각형 두 개가 경계선의 한 픽셀을 "동시에" 차지하지 않는다
    constexpr bool Contains(const Rect& r, Vec2 p) {
        return p.x >= r.x && p.x < r.x + r.width
            && p.y >= r.y && p.y < r.y + r.height;
    }


}