#include "Easing.h"
#include <cmath>
#include <numbers>   // std::numbers::pi_v (C++20 표준 원주율 상수)

namespace Engine::Ease {

	float Linear(float t) { return t; }

	// 제곱: 0.5 → 0.25. 처음엔 거의 안 움직이다가 점점 빨라진다
	float InQuad(float t) { return t * t; }

	// InQuad 를 "뒤집은" 것: 1 - (거꾸로 흐르는 시간)²
	float OutQuad(float t) { return 1.0f - (1.0f - t) * (1.0f - t); }

	// 앞 절반은 InQuad, 뒤 절반은 OutQuad 를 반씩 줄여서 이어 붙인다
	float InOutQuad(float t)
	{
		if (t < 0.5f)
			return 2.0f * t * t;
		const float u = -2.0f * t + 2.0f;   // 뒤 절반: 1 → 0 으로 줄어드는 값
		return 1.0f - u * u / 2.0f;
	}

	// 세제곱이라 OutQuad 보다 "더 빨리 다가가서 더 오래 천천히"
	float OutCubic(float t)
	{
		const float u = 1.0f - t;
		return 1.0f - u * u * u;
	}

	// cos 의 0~π 구간(1 → -1)을 0 → 1 로 옮긴 것. 아주 부드럽게 출발·도착
	float InOutSine(float t)
	{
		// pi_v<float>: float 형 π. 3.14f 처럼 직접 쓰는 것보다 정확하고 이름으로 뜻이 보인다
		return -(std::cos(std::numbers::pi_v<float> *t) - 1.0f) / 2.0f;
	}

	// 1 을 살짝(약 10 %) 넘었다가 돌아온다
	//  c1 = 넘치는 정도. 1.70158 은 "10% 넘침" 이 되도록 정한 관례 값
	float OutBack(float t)
	{
		constexpr float c1 = 1.70158f;
		constexpr float c3 = c1 + 1.0f;
		const float u = t - 1.0f;   // -1 → 0
		return 1.0f + c3 * u * u * u + c1 * u * u;
	}

	// 포물선(n1 * t²) 4개를 이어 붙여서 "떨어져서 세 번 튀는" 모양을 만든다
	//  d1 = 2.75: 구간을 1 : 1 : 0.5 : 0.25 비율(점점 짧게 튄다)로 나누는 값
	//  두 번째 구간부터는 꼭짓점을 1 아래(0.75, 0.9375, 0.984375)에 둬서 점점 낮게 튄다
	float OutBounce(float t)
	{
		constexpr float n1 = 7.5625f;
		constexpr float d1 = 2.75f;

		if (t < 1.0f / d1)
			return n1 * t * t;            // 처음 떨어지는 구간
		if (t < 2.0f / d1) {
			t -= 1.5f / d1;               // 구간의 가운데를 0 으로 옮긴다 → 그 지점이 포물선 꼭짓점
			return n1 * t * t + 0.75f;
		}
		if (t < 2.5f / d1) {
			t -= 2.25f / d1;
			return n1 * t * t + 0.9375f;
		}
		t -= 2.625f / d1;
		return n1 * t * t + 0.984375f;
	}
}