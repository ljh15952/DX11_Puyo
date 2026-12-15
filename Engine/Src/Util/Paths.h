#pragma once
#include <filesystem>

// ---------------------------------------------------------------
// 특별한 폴더 위치 찾기
//
// ■ 왜 실행 파일 옆에 저장하지 않나?
//   배포된 게임은 보통 C:\Program Files\... 에 설치된다
//   그 폴더는 관리자 권한 없이는 쓰기 금지 → 세이브가 실패한다
//   Windows 의 약속: "사용자별로 바뀌는 데이터" 는 사용자 폴더의 AppData 에 둔다
//
// ■ AppData 는 둘
//   Roaming (%APPDATA%)      설정·세이브처럼 작은 것. 회사 PC 등에서는 로그인한 다른 PC 로 따라간다
//   Local   (%LOCALAPPDATA%) 캐시·큰 파일처럼 이 PC 에만 있으면 되는 것
// ---------------------------------------------------------------

namespace Engine::Paths {
	// %APPDATA% (예: C:\Users\이름\AppData\Roaming). 찾지 못하면 빈 경로
	std::filesystem::path GetAppDataDirectory();

	// 지금 실행 중인 exe 가 있는 폴더 (예: D:\...\bin\x64\Release). 찾지 못하면 빈 경로
	//  "현재 폴더(작업 폴더)" 와는 다르다: 작업 폴더는 실행하는 방법에 따라 바뀐다
	std::filesystem::path GetExeDirectory();
}

