#include "Log.h"
#include <Windows.h>
#include <fstream>
#include <string>
#include <algorithm>   // std::sort
#include <vector>
#include "Util\StringUtil.h"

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

		// 남길 로그 파일 수 (최근 7개)
		constexpr size_t kKeepFiles = 7;

		void DeleteOldLogs(const std::filesystem::path& directory)
		{
			std::error_code ec;
			std::vector<std::filesystem::path> logs;

			// directory_iterator: 폴더 안의 항목을 하나씩 (하위 폴더로는 안 들어감)
			for (const auto& entry : std::filesystem::directory_iterator(directory, ec))
				if (entry.path().extension() == ".log")
					logs.push_back(entry.path());

			if (logs.size() <= kKeepFiles)
				return;

			// 이름을 YYYY-MM-DD 로 지은 이유
			// 0 을 채운 "년-월-일" 은 글자순으로 정렬하면 그대로 날짜순이 된다
			// 날짜 계산(윤년, 월말…) 없이 sort 한 번으로 "오래된 것" 을 앞으로 모은다
			// (12-4.log 처럼 0 을 안 채우면 "12-10" < "12-4" 가 되어 깨진다)
			std::sort(logs.begin(), logs.end());

			// 앞쪽(오래된 것)부터 지워서 kKeepFiles 개만 남긴다
			for (size_t i = 0; i < logs.size() - kKeepFiles; ++i)
				std::filesystem::remove(logs[i], ec);
		}


		// "D:\...\Engine\Src\Texture\Texture.cpp" → "Texture.cpp"
		// std::filesystem::path 를 쓰지 않는 이유: 경로에 일본어가 있는데
		// file_name() 은 UTF-8 이고 path 는 char* 를 CP932 로 읽으려 해서 변환 예외가 날 수 있다
		// → 마지막 \ 나 / 뒤만 잘라내는 단순한 방법이 안전
		std::string_view FileNameOnly(std::string_view path)
		{
			const size_t pos = path.find_last_of("\\/");
			return (pos == std::string_view::npos) ? path : path.substr(pos + 1);
		}

		// HRESULT → OS 가 가진 설명 문장 ("指定されたファイルが見つかりません。" 등. OS 언어로 나온다)
		std::string HResultText(long hr)
		{
			wchar_t* buffer = nullptr;
			// FORMAT_MESSAGE_ALLOCATE_BUFFER: 버퍼를 OS 가 할당해서 buffer 에 넣어 준다 (나중에 LocalFree)
			// 이 플래그일 때는 "포인터의 주소" 를 LPWSTR 로 위장해서 넘기는 게 API 의 규칙이라 reinterpret_cast 가 필요
			const DWORD len = FormatMessageW(
				FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
				nullptr, static_cast<DWORD>(hr), 0, reinterpret_cast<LPWSTR>(&buffer), 0, nullptr);

			if (len == 0)
				return "(설명 없음)"; // D3D 전용 코드 등은 OS 가 설명을 모를 수 있다

			std::wstring text(buffer, len);
			LocalFree(buffer); // OS 가 할당한 것은 OS 방식으로 해제

			// 설명 끝에 붙어 오는 줄바꿈 "\r\n" 제거 (로그 한 줄이 두 줄로 쪼개지지 않게)
			while (!text.empty() && (text.back() == L'\r' || text.back() == L'\n'))
				text.pop_back();
			return ToUtf8(text);
		}

	}

	bool Init(const std::filesystem::path& directory)
	{
		std::error_code ec;
		std::filesystem::create_directories(directory, ec);

		SYSTEMTIME t;
		GetLocalTime(&t);

		// path / 문자열 = 경로 이어 붙이기 ("Logs" / "2026-12-04.log" → "Logs\2026-12-04.log")
		// operator/ 를 path 가 오버로딩해 둔 것. 구분자(\ 나 /)를 알아서 넣어 준다
		const std::filesystem::path filePath =
			directory / std::format("{:04}-{:02}-{:02}.log", t.wYear, t.wMonth, t.wDay);

		// 열기 "전에" 확인 (열면 파일이 생겨 버리니까)
		const bool isNewFile = !std::filesystem::exists(filePath, ec);

		// app(append): 항상 파일 끝에 쓴다. 기존 내용은 그대로
		g_file.open(filePath, std::ios::out | std::ios::app);
		if (!g_file.is_open())
			return false;

		if (isNewFile)
			g_file << "\xEF\xBB\xBF";   // BOM 은 파일 맨 앞에 딱 한 번만
		else
			g_file << "\n";             // 이전 회차와 빈 줄로 띄운다

		// 회차 구분선: 같은 날 여러 번 실행해도 어디서부터가 이번 실행인지 보이게
		g_file << std::format("===== 실행 시작 {:04}-{:02}-{:02} {:02}:{:02}:{:02} =====\n",
			t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
		g_file.flush();

		// 오늘 파일을 "만든 뒤에" 정리 → 오늘 것은 항상 가장 최신이라 절대 지워지지 않는다
		DeleteOldLogs(directory);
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

	bool Failed(long hr, std::string_view what, std::source_location where)
	{
		if (hr >= 0)
			return false; // FAILED() 매크로와 같은 판정: HRESULT 는 음수(최상위 비트 1)가 실패

		// {:08X} = 16진수 대문자 8자리. HRESULT 는 보통 16진수로 검색한다 (0x80070002 등)
		// unsigned 로 바꾸는 이유: 음수 long 을 16진수로 찍으면 -7FF8FFFE 처럼 부호가 붙는다
		Error("{} 실패 hr=0x{:08X} {} ({}:{})",
			what, static_cast<unsigned long>(hr), HResultText(hr),
			FileNameOnly(where.file_name()), where.line());
		return true;
	}
}

