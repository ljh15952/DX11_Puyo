#include "StringUtil.h"
#include <Windows.h>

namespace Engine {

	std::wstring ToWide(std::string_view utf8)
	{
		if (utf8.empty())
			return {};
		// MultiByteToWideChar 를 두 번 부르는 관용구: 1번째 = 필요한 길이만 묻기, 2번째 = 실제 변환
		const int len = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
		std::wstring w(len, L'\0');
		MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), w.data(), len);
		return w;
	}

	std::string ToUtf8(std::wstring_view wide)
	{
		if (wide.empty())
			return {};
		// ToWide 의 반대 방향. 같은 "두 번 부르기" 관용구
		// 마지막 nullptr, nullptr: 변환 못 하는 글자를 대체할 문자 지정 (UTF-8 은 모든 글자를 표현할 수 있어서 필요 없음)
		const int len = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()),
			nullptr, 0, nullptr, nullptr);
		std::string s(len, '\0');
		WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()),
			s.data(), len, nullptr, nullptr);
		return s;
	}

	std::string AnsiToUtf8(std::string_view ansi)
	{
		if (ansi.empty())
			return {};
		// ANSI → UTF-16 → UTF-8 의 2단계 (Windows 에는 코드 페이지끼리 바로 바꾸는 API 가 없다)
		// CP_ACP = "이 PC 의 ANSI 코드 페이지" (Active Code Page). 일본어 Windows 라면 CP932
		const int len = MultiByteToWideChar(CP_ACP, 0, ansi.data(), static_cast<int>(ansi.size()), nullptr, 0);
		std::wstring w(len, L'\0');
		MultiByteToWideChar(CP_ACP, 0, ansi.data(), static_cast<int>(ansi.size()), w.data(), len);
		return ToUtf8(w);
	}

}