#pragma once
#include <functional>   // std::function
#include <string>
#include "Math\MathTypes.h"

namespace Engine {

	class Input;
	class SpriteRenderer;
	class BitmapFont;


	// ---------------------------------------------------------------
	// 버튼 겉모습 묶음. 멤버 기본값 = 지금까지 쓰던 모양
	// 생성자를 만들지 않는다 → 집합체(aggregate) 유지 → 아래 두 방법이 다 된다
	// ① ButtonStyle s;  s.textColor = ...;          (기본값에서 필요한 것만 바꾸기)
	// ② ButtonStyle{ .borderHighlight = ... }       (C++20 지정 초기화: 이름 붙인 것만 채우고 나머지는 기본값)
	// 단, 이름은 "선언된 순서대로" 써야 한다 (순서를 뒤집으면 컴파일 에러)
	// ---------------------------------------------------------------
	struct ButtonStyle {
		float borderWidth = 2.0f; // 테두리 두께(px). 0 이면 테두리 없음
		Color borderNormal{ 0.45f, 0.45f, 0.55f, 1.0f };
		Color borderHighlight{ 1.00f, 0.90f, 0.30f, 1.0f }; // 강조(호버·포커스) 때. 제목과 같은 노랑
		Color fillNormal{ 0.15f, 0.15f, 0.22f, 0.9f };
		Color fillHighlight{ 0.25f, 0.25f, 0.38f, 0.9f };
		Color fillPressed{ 0.08f, 0.08f, 0.12f, 0.9f };
		Color textColor = Colors::White;
		float textScale = 1.0f; // 정수(1, 2)면 글자가 또렷하다
		float pressOffset = 2.0f; // 눌린 동안 글자가 내려가는 양(px)
	};

	// 개인 적으로 버튼을 부모 클래스로 두고 그 아래로 일반 버튼이나, 토글·라디오·체크박스 등등 여러가지 버튼 추가하는게 구조적으로 좋을것같다고 생각함



	// ---------------------------------------------------------------
	// 마우스로 누르는 사각형 버튼 (글자 1줄)
	//  "클릭" = 이 버튼 위에서 누르고 + 이 버튼 위에서 뗐다
	//  눌렀다가 밖으로 끌고 나가서 떼면 취소된다
	// ---------------------------------------------------------------

	class Button {

	public:
		// std::function<void()>: "인자 없음·반환 없음으로 부를 수 있는 것" 이면 무엇이든 담는 상자
		// 일반 함수, 람다(캡처 포함) ... 실제 타입이 전부 달라도 이 한 타입으로 보관할 수 있다
		// using = 타입에 별명 붙이기 (typedef 의 현대판)
		using Callback = std::function<void()>;


		// style = {} : "기본 인자". 안 넘기면 ButtonStyle{} (= 멤버 기본값 그대로) 가 들어간다
		// 기본 인자는 선언(.h)에만 쓰고 정의(.cpp)에는 쓰지 않는다 (두 번 쓰면 컴파일 에러)
		Button(const Rect& rect, std::string label, Callback onClick, const ButtonStyle& style = {});

		// Menu 가 버튼을 다시 배치하거나 모양을 바꿀 때 쓴다
		void SetRect(const Rect& rect) { m_rect = rect; }
		void SetStyle(const ButtonStyle& style) { m_style = style; }

		// 마우스 판정. 클릭이 완성되면 onClick 을 부르고 true 를 돌려준다
		// (혼자 쓸 때는 반환값을 무시해도 된다. Menu 는 이걸 보고 "이번 프레임은 끝" 을 판단)
		bool Update(const Input& input);

		void Click(); // 마우스 없이 "눌린 것으로" 친다 (Menu 의 Enter 키용)
		bool IsHovered() const { return m_hovered; }

		// 혼자 쓸 때: 강조 = "마우스가 위에 있나" (아래 3인자 버전에 m_hovered 를 넘겨 위임)
		void Draw(SpriteRenderer& renderer, const BitmapFont& font) const { Draw(renderer, font, m_hovered); }
		// 강조 여부를 "밖에서" 정할 때 (Menu 가 포커스 번호로 정한다)
		void Draw(SpriteRenderer& renderer, const BitmapFont& font, bool highlighted) const;

	private:
		Rect m_rect;
		std::string m_label;
		Callback m_onClick;

		bool m_hovered = false; // 마우스가 위에 있다
		bool m_pressed = false; // 이 버튼 위에서 눌렀고 아직 안 뗐다 ("장전" 상태)

		ButtonStyle m_style;   // 값으로 보관 (float 몇 개짜리 작은 구조체라 복사 비용이 거의 없다)
	};

}