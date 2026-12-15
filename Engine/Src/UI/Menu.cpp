#include "Menu.h"
#include <utility> // std::move
#include "Input\Input.h"

namespace Engine {

	void Menu::SetLayout(Vec2 center, Vec2 itemSize, float gap, MenuDirection direction)
	{
		m_center = center;
		m_itemSize = itemSize;
		m_gap = gap;
		m_direction = direction;
		Relayout();   // 버튼을 먼저 넣고 나중에 SetLayout 해도 맞게
	}

	void Menu::SetStyle(const ButtonStyle& style)
	{
		m_style = style;
		for (auto& button : m_buttons)
			button.SetStyle(style);
	}

	void Menu::SetOnCancel(Button::Callback onCancel)
	{
		m_onCancel = std::move(onCancel);
	}

	void Menu::AddItem(std::string label, Button::Callback onClick)
	{
		// 위치는 Relayout 이 정하니 일단 빈 Rect{} 로 만든다
		m_buttons.emplace_back(Rect{}, std::move(label), std::move(onClick), m_style);
		Relayout();
	}

	void Menu::SetFocus(int index)
	{
		if (index >= 0 && index < static_cast<int>(m_buttons.size()))
			m_focus = index;
	}

	void Menu::Relayout()
	{
		const int count = static_cast<int>(m_buttons.size());
		const bool horizontal = (m_direction == MenuDirection::Horizontal);

		// 한 칸 = 버튼 + 간격.  덩어리 전체 길이 = 버튼 n 개 + 간격 (n-1) 개 = 한 칸 × n - 간격
		const float step = (horizontal ? m_itemSize.x : m_itemSize.y) + m_gap;
		const float total = step * static_cast<float>(count) - m_gap;

		// 덩어리의 왼쪽 위 = 가운데 - 덩어리 크기의 절반 (Vec2 연산자를 그대로 쓴다)
		const Vec2 blockSize = horizontal ? Vec2{ total, m_itemSize.y } : Vec2{ m_itemSize.x, total };
		const Vec2 topLeft = m_center - blockSize * 0.5f;

		for (int i = 0; i < count; ++i) {
			// i 번째 버튼 = 왼쪽 위에서 방향으로 i 칸
			const float offset = step * static_cast<float>(i);
			const Vec2 pos = topLeft + (horizontal ? Vec2{ offset, 0.0f } : Vec2{ 0.0f, offset });
			m_buttons[i].SetRect(MakeRect(pos, m_itemSize));
		}
	}

	void Menu::Update(const Input& input)
	{
		// 0) 취소(ESC): 버튼이 하나도 없어도 동작하게 맨 앞에서
		if (m_onCancel && input.IsPressed(VK_ESCAPE)) {
			m_onCancel();
			return;
		}

		if (m_buttons.empty())
			return;
		const int count = static_cast<int>(m_buttons.size());

		// 1) 키보드: 방향에 맞는 키로 포커스 이동 (꾹 누르면 반복)
		//  끝에서 반대쪽 끝으로 도는 것은 "새로 누른 순간" 에만
		//  → 꾹 누르고 있으면 끝에서 멈춘다 (계속 빙빙 돌면 원하는 항목에서 손을 떼기 어렵다)
		const bool horizontal = (m_direction == MenuDirection::Horizontal);
		const int prevKey = horizontal ? VK_LEFT : VK_UP;
		const int nextKey = horizontal ? VK_RIGHT : VK_DOWN;
		if (input.IsRepeated(prevKey)) {
			if (m_focus > 0)
				--m_focus;
			else if (input.IsPressed(prevKey))
				m_focus = count - 1;
		}
		if (input.IsRepeated(nextKey)) {
			if (m_focus < count - 1)
				++m_focus;
			else if (input.IsPressed(nextKey))
				m_focus = 0;
		}

		// 2) 마우스: "이번 프레임에 움직였을 때만" 호버가 포커스를 가져간다
		// 이 조건이 없으면: 마우스가 0번 위에 가만히 있는 동안 매 프레임 포커스 = 0 으로 덮어써서
		// ↓ 키를 눌러도 바로 0번으로 되돌아간다 → 키보드가 먹통이 된다
		const Vec2 delta = input.GetMouseDelta();
		const bool mouseMoved = (delta.x != 0.0f || delta.y != 0.0f);

		for (int i = 0; i < count; ++i) {
			// 클릭이 완성됐으면 그 버튼의 일(콜백)은 이미 끝났다 → 이번 프레임은 여기까지
			// (같은 프레임에 Enter 까지 처리해서 "두 가지 일" 이 예약되는 걸 막는다)
			if (m_buttons[i].Update(input))
				return;
			if (mouseMoved && m_buttons[i].IsHovered())
				m_focus = i;
		}

		// 3) 확정: Enter 또는 Space → 포커스가 있는 버튼을 "클릭한 것으로" 친다
		if (input.IsPressed(VK_RETURN) || input.IsPressed(VK_SPACE))
			m_buttons[m_focus].Click();
	}

	void Menu::Draw(SpriteRenderer& renderer, const BitmapFont& font) const
	{
		// 강조는 마우스 위치가 아니라 "포커스" 로 정한다 → 강조되는 버튼은 언제나 하나
		// (호버로 강조하면: 키보드로 2번에 갔는데 마우스는 0번 위 → 둘 다 강조돼 헷갈린다)
		for (int i = 0; i < static_cast<int>(m_buttons.size()); ++i)
			m_buttons[i].Draw(renderer, font, i == m_focus);
	}


}