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

bool Board::DropOneStep()
{
	bool moved = false;

	// ★ 아래 줄부터 위로 훑는다 (y = 맨 아래 바로 윗줄 → 0)
	//  - 맨 아랫줄(kHeight-1)은 더 내려갈 곳이 없으니 kHeight-2 부터
	//  - 위에서부터 훑으면: y=3 의 뿌요를 4 로 옮김 → 다음에 y=4 를 보면 방금 그 뿌요를 또 옮김 → ...
	//    한 번 호출에 바닥까지 순간이동한다 (아래 실험 1)
	//  - 아래에서부터 훑으면 옮긴 뿌요는 이미 지나간 줄이라 다시 안 본다 → 정확히 한 칸
	//    쌓여서 떠 있는 뿌요 더미는 아래 것이 비켜 준 자리로 위 것도 같이 한 칸 → 더미째 함께 내려온다

	for (int y = kHeight - 2; y >= 0; --y) {
		for (int x = 0; x < kWidth; ++x) {
			if (m_cells[y][x] != PuyoColor::None && m_cells[y + 1][x] == PuyoColor::None) {
				m_cells[y + 1][x] = m_cells[y][x]; // 아래 칸으로 복사
				m_cells[y][x] = PuyoColor::None; // 원래 칸은 비움
				moved = true;
			}
		}
	}

	return moved;
}

void Board::Set(int x, int y, PuyoColor color)
{
	if (IsInside(x, y)) 
		m_cells[y][x] = color;
}

