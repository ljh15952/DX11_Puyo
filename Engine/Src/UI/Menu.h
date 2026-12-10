#pragma once
#include <string>
#include <vector>
#include "UI\Button.h" // vector<Button> 은 Button 의 크기를 알아야 해서 전방 선언으로는 부족

namespace Engine {

	// ---------------------------------------------------------------
	// 세로로 늘어선 버튼 묶음 + 키보드 "포커스"
	//  포커스 = 지금 Enter 를 누르면 실행될 버튼 (화면에서는 강조 표시)
	//  키보드: ↑↓ 로 포커스 이동, Enter 로 실행
	//  마우스: 움직여서 올리면 포커스가 따라오고, 클릭하면 바로 실행
	// ---------------------------------------------------------------

	class Menu {

	public:

		// 배치 규칙. AddItem 전에 부른다
		// topCenter: 메뉴의 가운데 x 와 첫 버튼의 위 y / itemSize: 버튼 하나 크기 / gap: 버튼 사이 간격
		void SetLayout(Vec2 topCenter, Vec2 itemSize, float gap);

		// 위에서부터 차례로 쌓인다. 넣은 순서 = 포커스 번호
		void AddItem(std::string label, Button::Callback onClick);

		void Update(const Input& input);
		void Draw(SpriteRenderer& renderer, const BitmapFont& font) const;

	private:
		std::vector<Button> m_buttons;
		int m_focus = 0;   // 포커스가 있는 버튼 번호

		Vec2 m_topCenter;
		Vec2 m_itemSize{ 200.0f, 44.0f };
		float m_gap = 12.0f;
	};

}