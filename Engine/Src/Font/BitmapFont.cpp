#include "BitmapFont.h"
#include "Sprite\SpriteRenderer.h"
#include <algorithm>

namespace Engine {

	bool BitmapFont::Init(std::shared_ptr<Texture> texture, int cellWidth, int cellHeight, char firstChar, int columns)
	{
		if (!texture) // shared_ptr 는 bool 처럼 쓸 수 있다 (nullptr 이면 false)
			return false;
		m_texture = std::move(texture); // move: 복사(+1) 없이 소유권만 옮긴다. texture 는 빈 상태가 됨

		m_cellW = static_cast<float>(cellWidth);
		m_cellH = static_cast<float>(cellHeight);
		m_firstChar = firstChar;
		m_columns = columns;

		// 행 수는 이미지 높이로 계산한다 → 시트에 행을 추가해도 코드를 안 고쳐도 된다
		int rows = static_cast<int>(m_texture->GetHeight()) / cellHeight;
		m_glyphCount = m_columns * rows;
		return true;
	}

	void BitmapFont::Draw(SpriteRenderer& renderer, std::string_view text, Vec2 pos, float scale, const Color& color) const
	{
		const float w = m_cellW * scale;
		const float h = m_cellH * scale;

		// 펜(pen): 다음 글자를 찍을 위치. 한 글자 찍을 때마다 오른쪽으로 한 칸
		//  pos 는 값으로 받은 복사본이라 직접 움직여도 되지만, 줄바꿈 때 "처음 x" 가 필요해서 따로 둔다
		Vec2 pen = pos;

		for (char ch : text) {
			if (ch == '\n') {
				// 줄바꿈: 왼쪽 끝으로 돌아가고 한 줄 아래로
				pen.x = pos.x;
				pen.y += h;
				continue;
			}

			// unsigned char 로 바꾸는 이유
			// MSVC 의 char 는 부호 있음(-128~127). 128 이상의 바이트(UTF-8 한글 조각 등)는
			// 음수가 되어 index 가 이상한 값이 된다 → 0~255 로 읽도록 바꾼 뒤 뺀다
			int index = static_cast<unsigned char>(ch) - static_cast<unsigned char>(m_firstChar);

			// 공백은 그릴 게 없다(칸은 차지). 시트에 없는 글자도 건너뛴다
			if (ch != ' ' && index >= 0 && index < m_glyphCount) {
				const float col = static_cast<float>(index % m_columns);
				const float row = static_cast<float>(index / m_columns);
				Rect source{
					col * m_cellW,
					row * m_cellH,
					m_cellW,
					m_cellH
				};
				renderer.DrawSprite(*m_texture, MakeRect(pen, Vec2{ w, h }), source, color);
			}
			pen.x += w; // 고정폭: 어떤 글자든 같은 폭만큼 전진
		}

	}

	float BitmapFont::MeasureWidth(std::string_view text, float scale) const
	{
		// 고정폭이라 "가장 긴 줄의 글자 수 × 칸 폭" 이면 끝
		size_t longest = 0;
		size_t current = 0;
		for (char ch : text) {
			if (ch == '\n') {
				current = 0;
				continue;
			}
			longest = std::max(longest, ++current);
		}
		return static_cast<float>(longest) * m_cellW * scale;
	}


	void BitmapFont::DrawCentered(SpriteRenderer& renderer, std::string_view text, Vec2 center, float scale, const Color& color) const
	{
		// 왼쪽 위 = 가운데 - 크기의 절반
		const Vec2 size{ MeasureWidth(text, scale), GetLineHeight(scale) };
		Draw(renderer, text, center - size * 0.5f, scale, color);
	}

}