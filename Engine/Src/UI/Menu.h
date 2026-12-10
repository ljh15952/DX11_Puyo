#pragma once
#include <string>
#include <vector>
#include "UI\Button.h" // vector<Button> 은 Button 의 크기를 알아야 해서 전방 선언으로는 부족

namespace Engine {

	// 버튼이 늘어서는 방향. 방향에 따라 포커스 이동 키도 바뀐다 (세로 ↑↓ / 가로 ←→)
	enum class MenuDirection { Vertical, Horizontal };

	// ---------------------------------------------------------------
	// 한 줄로 늘어선 버튼 묶음 + 키보드 "포커스"
	//  포커스 = 지금 확정 키를 누르면 실행될 버튼 (화면에서는 강조 표시)
	//  키보드: 방향키로 포커스 이동, Enter / Space 로 실행, ESC 로 취소(설정했을 때만)
	//  마우스: 움직여서 올리면 포커스가 따라오고, 클릭하면 바로 실행
	//
	//  배치는 "덩어리 전체의 가운데" 기준. 버튼을 추가할 때마다 전체를 다시 가운데로 맞춘다
	//  → 항목 수를 바꿔도 좌표 계산을 다시 할 필요가 없다
	// ---------------------------------------------------------------
	class Menu {

	public:
		// center: 메뉴 덩어리 전체의 가운데 / itemSize: 버튼 하나 크기 / gap: 버튼 사이 간격
		// 기본 인자 덕분에 세로 메뉴는 방향을 안 써도 된다
		void SetLayout(Vec2 center, Vec2 itemSize, float gap, MenuDirection direction = MenuDirection::Vertical);
		void SetStyle(const ButtonStyle& style); // 이미 있는 버튼 + 앞으로 추가할 버튼 전부
		void SetOnCancel(Button::Callback onCancel); // ESC 를 눌렀을 때 할 일 (안 정하면 ESC 는 무시)

		// 넣은 순서 = 포커스 번호 (세로는 위부터, 가로는 왼쪽부터)
		void AddItem(std::string label, Button::Callback onClick);

		// 처음 포커스를 정할 때 등. 범위 밖 번호는 무시 → AddItem "다음에" 부를 것
		void SetFocus(int index);
		int GetFocus() const { return m_focus; }

		void Update(const Input& input);
		void Draw(SpriteRenderer& renderer, const BitmapFont& font) const;

	private:
		void Relayout(); // 버튼 수나 배치 규칙이 바뀔 때마다 모든 버튼 위치를 다시 계산

		std::vector<Button> m_buttons;
		int m_focus = 0; // 포커스가 있는 버튼 번호

		Vec2 m_center;
		Vec2 m_itemSize{ 200.0f, 44.0f };
		float m_gap = 12.0f;
		MenuDirection m_direction = MenuDirection::Vertical;

		ButtonStyle m_style; // 새로 추가하는 버튼에 줄 모양
		Button::Callback m_onCancel; // 비어 있으면 ESC 무시
	};

}