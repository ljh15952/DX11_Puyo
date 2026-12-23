#include "FileUtil.h"
#include <algorithm>      // std::sort
#include <system_error>   // std::error_code
#include <vector>

namespace Engine::FileUtil {

	void KeepNewestFiles(const std::filesystem::path& directory,
		const std::filesystem::path& extension, std::size_t keep)
	{
		std::error_code ec;   // 예외 대신 여기에 실패를 받는다 (폴더가 없으면 반복이 0번 돌 뿐)
		std::vector<std::filesystem::path> files;

		// directory_iterator: 폴더 안의 항목을 하나씩 (하위 폴더로는 안 들어감)
		//  is_regular_file: "xxx.log" 라는 이름의 폴더가 섞여 있어도 파일만 고른다
		for (const auto& entry : std::filesystem::directory_iterator(directory, ec))
			if (entry.is_regular_file(ec) && entry.path().extension() == extension)
				files.push_back(entry.path());

		// ★ 이 검사가 없으면 아래의 size() - keep 이 위험하다
		//  size_t 는 부호가 없어서 3 - 7 = -4 가 아니라 약 1844경 → 반복문이 배열 밖까지 달린다
		if (files.size() <= keep)
			return;

		std::sort(files.begin(), files.end());   // 오래된 것이 앞으로

		for (std::size_t i = 0; i < files.size() - keep; ++i)
			std::filesystem::remove(files[i], ec);
	}

}