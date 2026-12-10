#pragma once
#include <functional>   // std::function
#include <string>
#include "Math\MathTypes.h"

namespace Engine {

	class Input;
	class SpriteRenderer;
	class BitmapFont;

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

		// label·onClick 을 "값으로" 받아서 멤버로 std::move → 복사 없이 옮겨 담는다
		Button(const Rect& rect, std::string label, Callback onClick);

		void Update(const Input& input); // 마우스 판정. 클릭이 완성되면 그 자리에서 onClick 을 부른다

		void Draw(SpriteRenderer& renderer, const BitmapFont& font) const; // 상태만 읽어서 그린다

	private:
		Rect m_rect;
		std::string m_label;
		Callback m_onClick;

		bool m_hovered = false; // 마우스가 위에 있다
		bool m_pressed = false; // 이 버튼 위에서 눌렀고 아직 안 뗐다 ("장전" 상태)
	};

}