#include "pch.h"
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
	for (auto& row : m_cells)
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

std::vector<Cell> Board::FindGroupsToClear(int minSize) const
{
	// 상하좌우 이웃 방향 (회전 표 kDX/kDY 와 같은 "테이블" 방식)
	static constexpr int kDX[4] = { 0, 1, 0, -1 };
	static constexpr int kDY[4] = { -1, 0, 1, 0 };

	std::vector<Cell> result;

	// 이미 어느 그룹에 들어간 칸인가. 보드와 같은 모양의 bool 표, {} = 전부 false
	std::array<std::array<bool, kWidth>, kHeight> visited{};

	for (int y = 0; y < kHeight; ++y) {
		for (int x = 0; x < kWidth; ++x) {
			PuyoColor color = m_cells[y][x];
			if (color == PuyoColor::None || visited[y][x])
				continue; // 빈 칸이거나 이미 조사한 칸 → 건너뛰기

			// ---- 여기서부터 (x, y) 를 시작으로 플러드 필 ----
			std::vector<Cell> group; // 이번 그룹에 모인 칸
			std::vector<Cell> stack{ {x,y} }; // 이웃을 아직 안 본 칸 (할 일 목록)
			visited[y][x] = true; // 넣을 때 표시. 꺼낼 때 표시하면 같은 칸이 목록에 여러 번 들어간다

			while (!stack.empty()) {
				Cell c = stack.back();
				stack.pop_back();

				group.push_back(c);

				for (int d = 0; d < 4; ++d) {
					int nx = c.x + kDX[d];
					int ny = c.y + kDY[d];
					if (!IsInside(nx, ny)) continue; // 보드 밖
					if (visited[ny][nx]) continue; // 이미 조사한 칸
					if (m_cells[ny][nx] != color) continue; // 색이 다름

					visited[ny][nx] = true;
					stack.push_back({ nx, ny });
				}
			}

			// 그룹이 충분히 크면 결과에 합치기
			// group.size() 는 size_t(부호 없는 정수) → int 와 비교하면 부호 경고가 나므로 변환
			if (static_cast<int>(group.size()) >= minSize) {
				result.insert(result.end(), group.begin(), group.end());
				// insert(넣을 위치, 시작, 끝): group 전체를 result 끝에 이어 붙인다
			}
		}
	}
	return result;
}

void Board::ClearCells(const std::vector<Cell>& cells)
{
	// 범위 for + const auto& : 각 원소를 복사 없이 읽기 전용으로
	for (const auto& c : cells)
		Set(c.x, c.y, PuyoColor::None);
}

void Board::Set(int x, int y, PuyoColor color)
{
	if (IsInside(x, y))
		m_cells[y][x] = color;
}

