#pragma once
#include <array>     // std::array
#include <cstdint>   // std::uint8_t
#include <vector>

// ---------------------------------------------------------------
// 뿌요 색 (칸 하나에 들어가는 값)
//  ■ enum class (C++11): "범위 있는 열거형"
//    - 쓸 때 PuyoColor::Red 처럼 반드시 소속을 붙인다 → 다른 enum 의 Red 와 이름 충돌 없음
//    - int 로 자동 변환되지 않는다 → if (color == 3) 같은 실수를 컴파일러가 막아 준다
//      정말 숫자가 필요하면 static_cast<int>(color) 로 명시
//  ■ : std::uint8_t  = 실제 저장 크기를 1바이트로 (기본은 int 4바이트). 6×12 칸이라 큰 의미는 없지만 관례
// ---------------------------------------------------------------

enum class PuyoColor : std::uint8_t {
	None = 0,
	Red, Green, Blue, Yellow, Purple,   // 1, 2, 3, 4, 5 (앞 값 + 1 이 자동으로)
	Count   // 6 = None 까지 포함한 개수. 색이 아니다 (MouseButton::Count 와 같은 관용구)
};

struct Cell {
	int x = 0;
	int y = 0;
};

// ---------------------------------------------------------------
// 6 × 12 보드. 그리기·입력은 모르는 "순수 데이터"
// 좌표: x = 왼쪽→오른쪽 0~5, y = 위→아래 0~11 (화면 좌표와 같은 방향)
// ---------------------------------------------------------------

class Board {
public:
	// static constexpr 멤버: 객체마다가 아니라 "클래스에 하나". Board::kWidth 로 어디서나 쓸 수 있다
	static constexpr int kWidth = 6;
	static constexpr int kHeight = 12;

	bool IsInside(int x, int y) const; // 보드 범위 안인가
	PuyoColor Get(int x, int y) const; // 범위 밖이면 None
	void Set(int x, int y, PuyoColor color); // 범위 밖이면 무시
	void Clear(); // 전부 빈 칸으로

	// 아래가 빈 뿌요를 "전부 한 칸씩" 떨어뜨린다. 하나라도 움직였으면 true
	// 한 번에 바닥까지 보내지 않고 한 칸씩 → 부르는 쪽(PuyoLogic)이 시간 간격을 두고 여러 번 불러서 애니메이션처럼 보이게
	bool DropOneStep();

	// 같은 색이 minSize 개 이상 이어진 칸들을 전부 찾는다 (보드는 안 바꿈 → const)
	// 여러 그룹이 동시에 생기면 전부 한 목록에 담는다 (동시 제거)
	std::vector<Cell> FindGroupsToClear(int minSize) const;

	// 목록의 칸을 비운다
	// const std::vector<Cell>& : 큰 목록을 복사하지 않고 읽기 전용으로 빌린다
	void ClearCells(const std::vector<Cell>& cells);

private:
	// ■ std::array<T, N>: 크기가 고정된 배열의 C++ 버전 (T arr[N] 과 메모리는 같다)
	//   장점: 복사·대입·.size()·범위 for 가 되고, 함수에 넘겨도 포인터로 변하지 않는다
	// ■ 2차원 = "배열의 배열". m_cells[y][x] 순서 = "y 번째 줄의 x 번째 칸"
	//   행(줄) 단위로 메모리에 나란히 놓인다
	// ■ {} : 전부 0 = PuyoColor::None 으로 초기화
	std::array<std::array<PuyoColor, kWidth>, kHeight> m_cells{};
};
