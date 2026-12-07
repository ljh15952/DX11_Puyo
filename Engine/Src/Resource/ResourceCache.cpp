#include "ResourceCache.h"
#include "Log\Log.h"
#include "Util\StringUtil.h"

namespace Engine {



	std::shared_ptr<Texture> ResourceCache::GetTexture(const std::wstring& path)
	{
		// find 는 못 찾으면 end() 를 돌려준다
		if (auto it = m_textures.find(path); it != m_textures.end())
			return it->second;
		// it->first = 키(경로), it->second = 값(텍스처). 복사 → 카운트 +1

		// make_shared: 객체 + 참조 카운트를 메모리 한 번에 할당 (new 를 따로 쓰는 것보다 빠르고 안전)
		auto texture = std::make_shared<Texture>();
		if (!texture->Load(m_device, path.c_str()))
			return nullptr; // 실패한 것은 등록하지 않는다. 원인은 Texture::Load 가 이미 로그에 남겼다

		Log::Info("텍스처 로드: {}", ToUtf8(path));
		m_textures.emplace(path, texture); // emplace: 표 안에서 바로 (키, 값) 쌍을 만든다
		return texture;
	}

	void ResourceCache::ReleaseUnused()
	{
		// std::erase_if (C++20): 조건이 true 인 원소를 전부 지운다
		// 예전에는 반복자를 돌리며 it = erase(it) 를 직접 써야 했다 (실수하기 쉬운 코드)
		// const auto& entry: "제네릭 람다". auto 인자 = 타입을 컴파일러가 채워 준다
		// entry 의 실제 타입은 std::pair<const std::wstring, std::shared_ptr<Texture>>
		std::erase_if(m_textures, [](const auto& entry)
			{
				// 구조화 바인딩 (C++17): pair 를 이름 붙은 두 변수로 풀기
				const auto& [path, texture] = entry;

				// use_count() == 1 → 들고 있는 것이 캐시 자신뿐
				if (texture.use_count() != 1)
					return false;
				Log::Info("텍스처 해제: {}", ToUtf8(path));
				return true; // 맵에서 빠지는 순간 카운트 0 → Texture 소멸 → SRV Release
			});
	}

}