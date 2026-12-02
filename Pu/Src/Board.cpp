#include "Board.h"

bool Board::IsInside(int x, int y) const
{
	return x >= 0 && x < kWidth && y >= 0 && y < kHeight;
}

PuyoColor Board::Get(int x, int y) const
{
	if (IsInside(x, y)) {
		return m_cells[y][x];
	}
	return PuyoColor::None;
}

void Board::Clear()
{
	for(auto& row:m_cells)
		row.fill(PuyoColor::None);
}

void Board::Set(int x, int y, PuyoColor color)
{
	if (IsInside(x, y)) 
		m_cells[y][x] = color;
}
