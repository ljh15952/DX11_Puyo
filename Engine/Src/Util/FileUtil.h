#pragma once
#include <cstddef>      // std::size_t
#include <filesystem>

namespace Engine::FileUtil {

	// directory 안에서 확장자가 extension 인 파일을 "이름순 최신" keep 개만 남기고 지운다
	//  이름에 날짜가 0 을 채워 들어 있으면(2026-12-04.log, crash_20261215_153012.dmp) 이름순 = 날짜순
	//  하위 폴더는 건드리지 않는다. 지우기에 실패해도 조용히 넘어간다 (청소 때문에 게임이 멈추면 안 된다)
	//  예) KeepNewestFiles(L"Logs", L".log", 7);
	void KeepNewestFiles(const std::filesystem::path& directory,
		const std::filesystem::path& extension, std::size_t keep);

}