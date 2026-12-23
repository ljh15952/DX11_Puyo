#include "CrashHandler.h"
#include <Windows.h>
#include <DbgHelp.h>   // MiniDumpWriteDump (Windows.h 보다 뒤에 와야 한다)
#include <cwchar>      // swprintf, wcsncpy_s
#include <iterator>    // std::size
#include "Log\Log.h"
#include "Util\StringUtil.h"
#include "Util\FileUtil.h"

#pragma comment(lib, "dbghelp.lib")

namespace Engine::CrashHandler {

	namespace {
		// 죽는 순간에는 new·std::string(힙)을 되도록 쓰지 않는다
		//  힙이 망가져서 죽은 것일 수도 있다 → 거기서 또 할당하면 덤프도 못 남기고 끝난다
		//  그래서 경로는 Install 때 미리 "고정 크기 배열" 에 복사해 둔다
		wchar_t g_directory[MAX_PATH]{};

		// 처리되지 않은 예외가 났을 때 OS 가 불러 주는 함수
		//  WINAPI: Windows 가 부르는 함수의 호출 규약 (인자를 넘기는 약속)
		//  EXCEPTION_POINTERS: 예외 종류·주소 + 그 순간의 CPU 레지스터
		LONG WINAPI OnUnhandledException(EXCEPTION_POINTERS* info)
		{
			// 파일 이름: crash_20261215_153012.dmp (초까지 넣어서 덮어쓰지 않게)
			SYSTEMTIME t;
			GetLocalTime(&t);
			wchar_t path[MAX_PATH + 64];
			// %ls = wchar_t 문자열 (MSVC 의 swprintf 에서 %s 는 뜻이 헷갈리므로 %ls 로 못 박는다)
			swprintf(path, std::size(path), L"%ls\\crash_%04u%02u%02u_%02u%02u%02u.dmp",
				g_directory, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);

			bool written = false;
			const HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, nullptr,
				CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (file != INVALID_HANDLE_VALUE) {
				// 어느 스레드가 어떤 예외로 죽었는지 → 덤프를 열면 바로 그 줄로 간다
				MINIDUMP_EXCEPTION_INFORMATION exception{};
				exception.ThreadId = GetCurrentThreadId();
				exception.ExceptionPointers = info;
				exception.ClientPointers = FALSE;   // info 가 "이 프로세스" 의 주소라는 뜻

				// MiniDumpNormal: 호출 스택·스레드·모듈 목록 정도 (수십 KB~수 MB)
				//  변수 값까지 더 보고 싶으면 MiniDumpWithDataSegs 등을 | 로 더한다 (파일이 커진다)
				written = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file,
					MiniDumpNormal, &exception, nullptr, nullptr) != FALSE;
				CloseHandle(file);
			}

			// 여기부터는 "되면 좋고": 여기서 또 죽어도 덤프는 이미 남았다
			//  0xC0000005 = 접근 위반(널 포인터 등), 0xC0000094 = 정수 0 나누기
			Log::Error("크래시! 예외 코드 0x{:08X}, 덤프 {}",
				static_cast<unsigned>(info->ExceptionRecord->ExceptionCode), written ? "저장함" : "저장 실패");
			Log::Shutdown();

			wchar_t message[MAX_PATH + 128];
			if (written)
				swprintf(message, std::size(message), L"오류로 종료합니다.\n덤프 파일:\n%ls", path);
			else
				swprintf(message, std::size(message), L"오류로 종료합니다.\n(덤프 파일 저장 실패)");
			MessageBoxW(nullptr, message, L"Crash", MB_OK | MB_ICONERROR);

			// "처리했다" → Windows 기본 오류 창 없이 프로세스를 끝낸다
			return EXCEPTION_EXECUTE_HANDLER;
		}
	}

	void Install(const std::filesystem::path& directory)
	{
		std::error_code ec;
		std::filesystem::create_directories(directory, ec);

		// 예전 덤프는 최근 5개만. 죽는 순간이 아니라 "시작할 때" 정리한다
		//  (죽는 순간에는 힙을 쓰는 일을 되도록 피한다. 위의 설명과 같은 이유)
		FileUtil::KeepNewestFiles(directory, L".dmp", 5);

		// 절대 경로로: 나중에 작업 폴더가 바뀌어도 같은 곳에 남도록
		const std::wstring absolute = std::filesystem::absolute(directory, ec).wstring();
		// wcsncpy_s(..., _TRUNCATE): 넘치면 잘라서라도 복사 (넘쳐서 메모리를 덮어쓰지 않는다)
		wcsncpy_s(g_directory, absolute.c_str(), _TRUNCATE);

		// "처리되지 않은 예외가 나면 이 함수를 불러 줘" 를 OS 에 등록 (프로세스에 하나)
		SetUnhandledExceptionFilter(OnUnhandledException);
		Log::Info("크래시 핸들러 등록: {}", ToUtf8(absolute));
	}

}