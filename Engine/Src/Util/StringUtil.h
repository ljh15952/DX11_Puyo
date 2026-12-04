#pragma once
#include <string>
#include <string_view>

// 엔진의 문자열 규칙
// 엔진 안의 문자열(로그 등)은 UTF-8 std::string
// Windows API 에 넘길 때만 UTF-16 std::wstring (W 판 함수들)
// 경계에서 이 두 함수로 바꾼다
namespace Engine {
	std::wstring ToWide(std::string_view utf8);
	std::string ToUtf8(std::wstring_view wide);

	// ANSI(이 PC 의 코드 페이지. 일본어 Windows = CP932) → UTF-8
	//  A 판 API·오래된 라이브러리가 돌려주는 char 문자열용 (D3DCompile 에러 메시지 등)
	//  그대로 UTF-8 로그에 섞으면 일본어·한글 부분이 ? 로 깨진다
	std::string AnsiToUtf8(std::string_view ansi);
}


