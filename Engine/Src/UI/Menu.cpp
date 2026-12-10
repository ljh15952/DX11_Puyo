#include "Menu.h"
#include <utility> // std::move
#include "Input\Input.h"

namespace Engine {

	void Menu::SetLayout(Vec2 topCenter, Vec2 itemSize, float gap)
	{
		m_topCenter = topCenter;
		m_itemSize = itemSize;
		m_gap = gap;
	}

	void Menu::AddItem(std::string label, Button::Callback onClick)
	{
		// n 번째 버튼의 y = 첫 y + n × (버튼 높이 + 간격)
		const float n = static_cast<float>(m_buttons.size());
		const Rect rect{
			m_topCenter.x - m_itemSize.x * 0.5f,
			m_topCenter.y + n * (m_itemSize.y + m_gap),
			m_itemSize.x, m_itemSize.y };
		m_buttons.emplace_back(rect, std::move(label), std::move(onClick));
	}

	void Menu::Update(const Input& input)
	{
		if (m_buttons.empty())
			return; // 아래의 % count 가 0 으로 나누기가 되지 않게
		const int count = static_cast<int>(m_buttons.size());

		// 1) 키보드: 위아래로 포커스 이동 (끝에서 반대쪽 끝으로 돈다)
		if (input.IsPressed(VK_UP))
			m_focus = (m_focus - 1 + count) % count;
		if (input.IsPressed(VK_DOWN))
			m_focus = (m_focus + 1) % count;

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

		// 3) Enter: 포커스가 있는 버튼을 "클릭한 것으로" 친다
		if (input.IsPressed(VK_RETURN))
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