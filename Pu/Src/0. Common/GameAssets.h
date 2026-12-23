#pragma once
#include <cstddef>    // std::size_t
#include <iterator>   // std::size
#include <memory>     // std::shared_ptr
#include "Engine.h"
#include "2. Board\Board.h"   // PuyoColor

// ---------------------------------------------------------------
// 여러 씬이 같이 쓰는 "그림 규칙" 을 한 곳에
//  파일 경로, 칸 크기, 색처럼 "바꾸면 전부 같이 바뀌어야 하는 값" 은 한 곳에만 적는다
//  (같은 값이 4곳에 있으면, 3곳만 고치고 하나를 잊는 날이 온다)
//
// ■ 헤더에 함수 몸통·상수를 두려면 inline
//   여러 .cpp 가 이 헤더를 include 하면 같은 함수가 .cpp 마다 생겨서 "중복 정의" 링크 에러가 난다
//   inline = "같은 것이 여러 개 있어도 하나로 합쳐라"
//   constexpr "함수" 는 자동으로 inline 이지만, constexpr "변수" 는 inline 을 직접 붙인다
// ---------------------------------------------------------------
namespace GameAssets {

	// ---- 폰트 ----
	// 칸 20x32, 첫 글자 ' ', 16열 (뒤의 둘은 BitmapFont 의 기본값)
	inline bool LoadFont(Engine::BitmapFont& font, Engine::ResourceCache& resources)
	{
		return font.Init(resources.GetTexture(L"Assets/font_ascii.png"), 20, 32);
	}

	// ---- 뿌요 시트: 40x40 프레임이 가로로 4개 ----
	inline std::shared_ptr<Engine::Texture> LoadPuyoSheet(Engine::ResourceCache& resources)
	{
		return resources.GetTexture(L"Assets/puyo_sheet.png");
	}

	inline constexpr float kPuyoFrameSize = 40.0f;

	// 값 = 시트에서 몇 번째 프레임인가
	enum class PuyoFace { Normal, Blink, Happy, Surprised };

	// 얼굴 → 시트에서 잘라 올 영역
	constexpr Engine::Rect PuyoFrame(PuyoFace face)
	{
		return Engine::Rect{ static_cast<int>(face) * kPuyoFrameSize, 0.0f, kPuyoFrameSize, kPuyoFrameSize };
	}

	// ---- 뿌요 색 (흰색 시트에 곱하는 틴트) ----
	// 순서 = PuyoColor 의 순서
	inline constexpr Engine::Color kPuyoTints[] = {
		{ 0.00f, 0.00f, 0.00f, 0.0f },   // None
		{ 1.00f, 0.35f, 0.35f, 1.0f },   // Red
		{ 0.40f, 1.00f, 0.40f, 1.0f },   // Green
		{ 0.40f, 0.55f, 1.00f, 1.0f },   // Blue
		{ 1.00f, 0.95f, 0.35f, 1.0f },   // Yellow
		{ 0.80f, 0.45f, 1.00f, 1.0f },   // Purple
	};
	// 색을 추가하고 이 표를 잊으면 배열 밖을 읽는다 → 컴파일할 때 잡는다
	static_assert(std::size(kPuyoTints) == static_cast<std::size_t>(PuyoColor::Count),
		"PuyoColor 와 kPuyoTints 의 개수가 다릅니다");

	constexpr Engine::Color PuyoTint(PuyoColor color)
	{
		return kPuyoTints[static_cast<std::size_t>(color)];
	}

}