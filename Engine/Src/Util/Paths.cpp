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
}

