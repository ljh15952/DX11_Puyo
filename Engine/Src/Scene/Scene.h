#pragma once

namespace Engine {

    // ---- 전방 선언 (forward declaration) ----
    // "App 이라는 클래스가 어딘가 있다"고 이름만 알려 준다. #include 없이.
    // 참조(&)나 포인터(*)로만 쓸 때는 크기·내용을 몰라도 되므로 이걸로 충분하다
    // 왜 include 를 안 하나? App.h 도 Scene.h 를 include 하므로 서로 include 하면 "순환 include" → 컴파일 에러
    class App;
    class SpriteRenderer;

    // ---------------------------------------------------------------
    // 씬(화면 하나: 타이틀, 게임, 결과 ...)의 "약속"
    // ■ virtual: "자식 클래스가 바꿔 끼울 수 있는 함수".
    //  Scene* 로 들고 있어도 실제 객체가 GameScene 이면 GameScene 의 함수가 불린다 (다형성)
    // ■ = 0 : "순수 가상 함수". 몸통이 없고 자식이 반드시 만들어야 한다
    //  순수 가상 함수가 하나라도 있으면 "추상 클래스" → Scene s; 처럼 직접 만들 수 없다
    // ---------------------------------------------------------------
    class Scene {
    public:
        // 가상 소멸자: 부모 포인터(Scene*)로 자식(GameScene)을 delete 할 때
        // virtual 이 없으면 Scene 의 소멸자만 불리고 GameScene 의 멤버(텍스처 등)가 정리되지 않는다
        // → "상속해서 쓸 부모 클래스" 에는 항상 virtual ~ 를 붙인다
        virtual ~Scene() = default;

        // 씬 시작 시 한 번 (텍스처 로드 등). 실패하면 false
        // 순수 가상이 아니라 기본 몸통이 있음 → 자식이 필요할 때만 만들면 된다
        // App& /*app*/ : 이름을 주석 처리 = "이 인자는 안 쓴다"는 표시 (안 쓰는 인자 경고 방지)
        virtual bool OnEnter(App& /*app*/) { return true; }

        // 매 프레임: 로직 (입력, 이동)
        virtual void Update(App& app, float dt) = 0;

        // 매 프레임: 그리기만. 로직과 그리기를 나누면 "멈춤 화면에서 그리기만" 같은 것이 쉬워진다
        virtual void Draw(App& app, SpriteRenderer& renderer) = 0;

        // 씬이 끝날 때 한 번 (다음 씬으로 바뀌기 직전). 기본은 아무것도 안 함
        virtual void OnExit(App& /*app*/) {}
    };

}