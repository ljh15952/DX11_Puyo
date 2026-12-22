#include "Button.h"
#include <utility> // std::move
#include "Input\Input.h"
#include "Sprite\SpriteRenderer.h"
#include "Font\BitmapFont.h"

namespace Engine {

	// 멤버 초기화 리스트에서 std::move: 매개변수(복사본)의 내용물을 멤버로 "옮긴다"
	// std::string 이면 글자 버퍼 포인터만 넘어가고 글자 복사가 없다. 옮긴 뒤 매개변수는 빈 껍데기
	Button::Button(const Rect& rect, std::string label, Callback onClick, const ButtonStyle& style)
		: m_rect(rect), m_label(std::move(label)), m_onClick(std::move(onClick)), m_style(style)
	{
	}

	bool Button::Update(const Input& input)
	{
		m_hovered = Contains(m_rect, input.GetMousePos());


		// 1) 이 버튼 위에서 "막 눌렀다"
		if (m_hovered && input.IsMousePressed(MouseButton::Left))
			m_pressed = true;


		// 2) "막 뗐다" 지금도 위에 있으면 클릭 완성
		// 왜 IsMouseReleased 만 보면 안 되나:
		// 다른 곳(이전 씬 포함)에서 누른 채 끌고 와서 여기서 떼도 클릭이 돼 버린다
		if (input.IsMouseReleased(MouseButton::Left)) {
			const bool clicked = m_pressed && m_hovered;
			m_pressed = false;

			if (clicked) {
				Click();
				return true;
			}
		}
		// "뗐다" 신호 없이 버튼이 풀린 경우(포커스 상실) → 장전만 해제하고 클릭은 하지 않는다
		else if (!input.IsMouseDown(MouseButton::Left)) {
			m_pressed = false;
		}
		return false;
	}

	void Button::Click()
	{
		// std::function 이 비어 있으면(콜백 없이 만든 버튼) 부르면 예외 → bool 변환으로 확인
		if (m_onClick)
			m_onClick();
	}

	void Button::Draw(SpriteRenderer& renderer, const BitmapFont& font, bool highlighted) const {

		// "눌린 모양" 은 여전히 마우스 기준 (장전 + 위에 있음)
		const bool down = m_pressed && m_hovered;

		// 긴 이름을 매번 쓰지 않게 짧은 별명(참조). 복사가 아니라 m_style 그 자체를 가리킨다
		const ButtonStyle& s = m_style;
		const float b = s.borderWidth;

		// 강조색은 m_hovered 대신 인자 highlighted 로 정한다
		renderer.DrawRect(m_rect, highlighted ? s.borderHighlight : s.borderNormal);
		const Rect inner{ m_rect.x + b, m_rect.y + b, m_rect.width - b * 2, m_rect.height - b * 2 };
		renderer.DrawRect(inner, down ? s.fillPressed : (highlighted ? s.fillHighlight : s.fillNormal));

		// 글자: 버튼 한가운데. 눌린 동안 pressOffset 만큼 아래로 → "꾹 들어간" 느낌
		// 버튼 위치·크기를 정수로 두면 여기 결과도 정수 → 글자가 흐려지지 않는다
		Vec2 pos{
			m_rect.x + (m_rect.width - font.MeasureWidth(m_label, s.textScale)) * 0.5f,
			m_rect.y + (m_rect.height - font.GetLineHeight(s.textScale)) * 0.5f };
		if (down)
			pos.y += s.pressOffset;
		font.Draw(renderer, m_label, pos, s.textScale, s.textColor);
	}
}