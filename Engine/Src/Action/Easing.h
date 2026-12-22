#pragma once

// ---------------------------------------------------------------
// 이징(easing) 함수: "시간이 흐르는 모양" 을 바꾼다
//
//  진행률 t (0 = 시작, 1 = 끝) 를 받아서 "모양을 바꾼 진행률" 을 돌려준다
//  Linear(t) = t        → 일정한 속도 (기계적이다)
//  OutQuad(t)           → 처음엔 빠르고 끝에서 천천히 (멈추는 느낌이 자연스럽다)
//  OutBack(t)           → 1 을 살짝 넘었다가 돌아온다 (툭 튀어나오는 느낌)
//  OutBounce(t)         → 바닥에 떨어져 통통 튄다
//
//  모든 함수가 Func(0) = 0, Func(1) = 1 이다 → 출발점과 도착점은 그대로, 가는 길만 달라진다
//  모양은 https://easings.net 에서 그래프로 볼 수 있다 (이름·식이 거기와 같다)
//
//  In  = 시작이 느리다,  Out = 끝이 느리다,  InOut = 양쪽이 느리다
// ---------------------------------------------------------------

namespace Engine::Ease {

	// 함수 포인터 타입: "float 하나 받아서 float 를 돌려주는 함수" 의 주소
	//  Ease::OutQuad 처럼 함수 이름만 쓰면(괄호 없이) 그 함수의 주소가 된다
	//  캡처 없는 람다도 넘길 수 있다: [](float t) { return t * t * t; }
	//  (std::function 보다 가볍다. 이징은 "상태 없는 계산" 이라 이걸로 충분하다)
	using Func = float(*)(float t);

	float Linear(float t);
	float InQuad(float t);
	float OutQuad(float t);
	float InOutQuad(float t);
	float OutCubic(float t);
	float InOutSine(float t);
	float OutBack(float t);
	float OutBounce(float t);

}