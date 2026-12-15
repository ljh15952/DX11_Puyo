#include "Paths.h"
#include <Windows.h>
#include <ShlObj.h>   // SHGetKnownFolderPath, FOLDERID_RoamingAppData (KnownFolders.h)
#include "Log\Log.h"

#pragma comment(lib, "shell32.lib")   // SHGetKnownFolderPath
#pragma comment(lib, "ole32.lib")     // CoTaskMemFree

namespace Engine::Paths {

	std::filesystem::path GetAppDataDirectory() {

		// 환경 변수 %APPDATA% 를 읽어도 되지만, 환경 변수는 누구나 바꾸거나 지울 수 있다
		//  SHGetKnownFolderPath 는 OS 에 "진짜 위치" 를 묻는 정식 방법
		//  FOLDERID_RoamingAppData = 미리 정해진 폴더 ID (GUID). Documents, Desktop 등도 ID 가 있다
		PWSTR raw = nullptr;
		const HRESULT hr = SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &raw);

		std::filesystem::path result;
		if (SUCCEEDED(hr))
			result = raw;
		else
			Log::Warn("AppData 폴더를 찾지 못함 (0x{:08X})", static_cast<unsigned>(hr));

		// 문자열 메모리는 OS 가 할당했다 → 우리가 CoTaskMemFree 로 돌려줘야 한다
		//  문서 규칙: 성공이든 실패든 부른다 (nullptr 이면 아무것도 안 한다)
		CoTaskMemFree(raw);
		return result;
	}


	std::filesystem::path GetExeDirectory()
	{
		// GetModuleFileNameW(nullptr, ...) = 이 프로세스 exe 의 전체 경로 (...\Pu.exe)
		//  버퍼가 모자라면 "잘린 경로" 를 넣고 버퍼 크기를 돌려준다 → 크기를 두 배로 늘려 다시
		//  (MAX_PATH = 260 자. 긴 경로를 켠 PC 에서는 이보다 길 수 있다)
		std::wstring buffer(MAX_PATH, L'\0');
		for (;;) {
			const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
			if (length == 0) {
				Log::Warn("exe 경로를 얻지 못함 (에러 {})", GetLastError());
				return {};
			}
			if (length < buffer.size()) {   // 다 들어갔다
				buffer.resize(length);      // 뒤에 남은 L'\0' 들을 잘라 낸다
				break;
			}
			buffer.resize(buffer.size() * 2);
		}
		// parent_path: 마지막 \ 앞까지 (...\Pu.exe → ...)
		return std::filesystem::path(buffer).parent_path();
	}
}

