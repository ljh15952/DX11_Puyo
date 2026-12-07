#pragma once
// ---------------------------------------------------------------
// 미리 컴파일된 헤더 (PCH = Precompiled Header)
//
// 문제: .cpp 마다 <format>, <Windows.h>, <d3d11.h> 같은 거대한 헤더를 "매번 처음부터" 읽고 해석한다
//         (.cpp 10개면 같은 일을 10번)
// 해결: 이 헤더를 해석한 "결과" 를 .pch 파일로 한 번만 저장해 두고,
//         다른 .cpp 는 해석 대신 그 결과를 불러온다
//
// 여기에 넣는 것 = "거의 안 바뀌는" 헤더만
//   표준 라이브러리, 엔진 → OK
//   게임 헤더(GameScene.h 등) → X
//   여기 있는 파일이 하나라도 바뀌면 .pch 를 다시 만들고 Pu 의 모든 .cpp 를 다시 컴파일하기 때문
//   (엔진 헤더를 고치면 이 비용이 든다. 그래도 매번 전부 읽는 지금보다는 훨씬 싸다)
// ---------------------------------------------------------------

// 표준 라이브러리 (게임 쪽에서 자주 쓰는 것)
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <format>
#include <iterator>
#include <memory>
#include <random>
#include <string>
#include <string_view>
#include <vector>

// 엔진 전체 (Windows.h, d3d11.h 도 이 안에서 들어온다)
#include "Engine.h"