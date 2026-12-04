#pragma once
#include <filesystem>
#include <format>
#include <string_view>
#include <source_location>

// ---------------------------------------------------------------
// 로그: 클래스가 아니라 namespace 안의 함수 묶음
// 로그는 프로그램에 "하나만" 있으면 되고, 어디서든 객체 없이 부르고 싶다
// Log::Info(...) 처럼 바로 부를 수 있는 자유 함수가 가장 단순
// (싱글턴 클래스로 만들 수도 있지만 얻는 게 없다)
// 상태(열린 파일)는 Log.cpp 안에 숨긴다
// ---------------------------------------------------------------

namespace Engine::Log { //namespace Engine { namespace Log { 를 한 줄로

	enum class Level { Debug, Info, Warn, Error };

	// 로그 폴더를 받는다. 파일 이름은 날짜로 자동 (Logs/2026-12-04.log), 같은 날은 이어 쓰기
	bool Init(const std::filesystem::path& directory);
	void Shutdown();

	void Write(Level level, std::string_view message);

	// 가변 인자 템플릿 (variadic template)
	// template <class... Args> = "타입이 몇 개든, 무엇이든" 받는 함수
	// Info("점수 {}", 100)        → Args = int
	// Info("{} 연쇄 +{}", 2, 640) → Args = int, int
	//
	// std::format_string<Args...>
	// 서식 문자열을 "컴파일할 때" 검사한다
	// Info("{} {}", 1) 처럼 {} 개수와 인자 수가 안 맞으면 → 실행 전에 컴파일 에러
	// (printf 는 이걸 못 잡아서 실행 중에 깨진 값이나 크래시가 난다)
	//
	// Args&&... + std::forward: 받은 인자를 "받은 그대로" (복사 없이) format 에 넘기는 관용구
	//
	// 템플릿은 헤더에 본문을 쓴다: 컴파일러가 "부르는 쪽" 에서 타입을 보고 함수를 찍어 내기 때문

	template<class ... Args>
	void Debug(std::format_string<Args...> fmt, Args&&... args) {
		Write(Level::Debug, std::format(fmt, std::forward<Args>(args)...));
	}
	template <class... Args>
	void Info(std::format_string<Args...> fmt, Args&&... args)
	{
		Write(Level::Info, std::format(fmt, std::forward<Args>(args)...));
	}
	template <class... Args>
	void Warn(std::format_string<Args...> fmt, Args&&... args)
	{
		Write(Level::Warn, std::format(fmt, std::forward<Args>(args)...));
	}
	template <class... Args>
	void Error(std::format_string<Args...> fmt, Args&&... args)
	{
		Write(Level::Error, std::format(fmt, std::forward<Args>(args)...));
	}

	// HRESULT 실패 검사 + 로그
	// hr 타입을 long 으로 받는 이유: HRESULT 의 정체가 long 이다 (typedef)
	//
	// std::source_location (C++20): "이 함수를 부른 곳" 의 파일 이름·줄 번호
	// 기본 인자 = current() 는 "부르는 쪽" 에서 계산된다
	// → 부르는 사람은 아무것도 안 써도 Texture.cpp:65 같은 위치가 자동으로 들어온다
	bool Failed(long hr, std::string_view what,
		std::source_location where = std::source_location::current());
}