#pragma once
#include <filesystem>
#include <format>
#include <string_view>

// ---------------------------------------------------------------
// 로그: 클래스가 아니라 namespace 안의 함수 묶음
// 로그는 프로그램에 "하나만" 있으면 되고, 어디서든 객체 없이 부르고 싶다
// Log::Info(...) 처럼 바로 부를 수 있는 자유 함수가 가장 단순
// (싱글턴 클래스로 만들 수도 있지만 얻는 게 없다)
// 상태(열린 파일)는 Log.cpp 안에 숨긴다
// ---------------------------------------------------------------

namespace Engine::Log { //namespace Engine { namespace Log { 를 한 줄로

	enum class Level { Debug, Info, Warn, Error };

	// 파일 로그 시작. 폴더가 없으면 만든다. 실패해도 출력 창 로그는 계속 된다
	bool Init(const std::filesystem::path& filePath);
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
}