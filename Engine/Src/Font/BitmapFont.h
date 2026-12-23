#pragma once
#include <string_view>
#include "Texture\Texture.h"
#include "Math\MathTypes.h"
#include <memory>

namespace Engine {

	class SpriteRenderer; // 전방 선언

	// ---------------------------------------------------------------
	// 고정폭 비트맵 폰트: 글자 그림이 격자로 나열된 시트 1장
	//  글자 c 의 칸 번호 = c - firstChar
	//  칸 번호 → (열, 행) = (번호 % columns, 번호 / columns)
	//  ASCII 전용. 한글·일본어는 글자 수가 수천 개라 다른 방식이 필요 (나중 단계)
	// ---------------------------------------------------------------
	class BitmapFont {

	public:
		// shared_ptr 를 "값으로" 받는 이유: 이 함수가 그 소유권을 하나 "가져가서 보관" 하기 때문
		// 부르는 쪽이 넘긴 복사본을 std::move 로 멤버에 옮기면 카운트 증감이 한 번으로 끝난다
		// (보관하지 않고 잠깐 보기만 하는 함수라면 const Texture& 로 받는 게 맞다)
		// firstChar: 시트의 첫 칸에 있는 글자 (보통 ' ' = 32. 그 앞은 제어 문자라 그릴 게 없다)
		bool Init(std::shared_ptr<Texture> texture,
			int cellWidth, int cellHeight, char firstChar = ' ', int columns = 16);

		// pos: 첫 글자의 왼쪽 위 (픽셀). 줄바꿈('\n') 하면 pos.x 로 돌아온다
		void Draw(SpriteRenderer& renderer, std::string_view text, Vec2 pos,
			float scale = 1.0f, const Color& color = Colors::White) const;

		// center 가 글자의 "한가운데" 가 되게 한 줄을 그린다 (가로·세로 모두)
		//  가운데를 기준으로 하면 scale 이 바뀌어도 제자리에서 커지고 작아진다
		void DrawCentered(SpriteRenderer& renderer, std::string_view text, Vec2 center,
			float scale = 1.0f, const Color& color = Colors::White) const;

		// 가운데 정렬 등에 쓴다. 여러 줄이면 가장 긴 줄의 폭
		float MeasureWidth(std::string_view text, float scale = 1.0f) const;
		float GetLineHeight(float scale = 1.0f) const { return m_cellH * scale; }

	private:
		float m_cellW = 0.0f;
		float m_cellH = 0.0f;
		char m_firstChar = ' ';
		int m_columns = 16;   // 시트의 열 수.
		int m_glyphCount = 0;   // 시트에 들어 있는 글자 수.

		std::shared_ptr<Texture> m_texture;
	};

}