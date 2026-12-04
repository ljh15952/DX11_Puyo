#include "Log.h"
#include <Windows.h>
#include <fstream>
#include <string>

namespace Engine::Log {
	
	namespace {
		// 익명 namespace: 이 .cpp 밖에서는 보이지 않는 "숨은 전역"
		std::ofstream g_file;

		const char* LevelName(Level level)
		{
			// 폭을 5 글자로 맞춰 두면 로그 세로줄이 가지런해진다
			switch (level)
			{
			case Level::Debug: return "DEBUG";
			case Level::Info:  return "INFO ";
			case Level::Warn:  return "WARN ";
			case Level::Error: return "ERROR";
			}
			return "?????";
		}

		// UTF-8(std::string) → UTF-16(std::wstring)
		// /utf-8 옵션 덕분에 "연쇄" 같은 문자열 리터럴은 UTF-8 바이트로 들어 있다
		// OutputDebugStringA 로 그대로 내보내면 Windows 가 CP932(일본어 로캘)로 읽어서 글자가 깨진다
		// → W 판을 쓰려고 UTF-16 으로 바꾼다
		// MultiByteToWideChar 를 두 번 부르는 관용구: 1번째 = 필요한 길이만 묻기, 2번째 = 실제 변환
		std::wstring ToWide(std::string_view s)
		{
			if (s.empty())
				return {};
			const int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
			std::wstring w(len, L'\0');
			MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), len);
			return w;
		}
	}

	bool Init(const std::filesystem::path& filePath)
	{
		// "Logs/game.log" → "Logs" 폴더가 없으면 만든다
		// error_code 를 넘기는 판: 실패해도 예외를 던지지 않고 ec 에 결과만 담는다
		std::error_code ec;
		if (filePath.has_parent_path())
			std::filesystem::create_directories(filePath.parent_path(), ec);

		// trunc: 실행할 때마다 새로 쓴다 (이전 실행 로그는 지워짐)
		g_file.open(filePath, std::ios::out | std::ios::trunc);
		if (!g_file.is_open())
			return false;

		// UTF-8 BOM: 메모장·VS 가 이 파일을 확실히 UTF-8 로 열게 하는 표시 (소스 파일 BOM 과 같은 이유)
		g_file << "\xEF\xBB\xBF";
		return true;
	}

	void Shutdown()
	{
		if (g_file.is_open())
			g_file.close();
	}

	void Write(Level level, std::string_view message)
	{
#ifndef _DEBUG
		if (level == Level::Debug)
			return;   // Release 에서는 Debug 레벨을 버린다 (출시 빌드의 로그를 가볍게)
#endif
		// 현재 시각 (로컬 시간, 밀리초까지)
		SYSTEMTIME t;
		GetLocalTime(&t);

		// {:02} = 2자리, 빈자리 0 → 9시 5분 → "09:05"
		const std::string line = std::format("[{:02}:{:02}:{:02}.{:03}] [{}] {}\n",
			t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, LevelName(level), message);

		OutputDebugStringW(ToWide(line).c_str());

		if (g_file.is_open())
		{
			g_file << line;
			// flush: 버퍼에 모아 둔 것을 지금 바로 디스크에 쓴다
			// 안 하면 크래시했을 때 "죽기 직전의 몇 줄" 이 버퍼에 남은 채 사라진다
			// 정작 가장 필요한 로그가 없다. 매 줄 flush 는 느리지만 지금 규모에선 문제없다
			g_file.flush();
		}
	}
}

