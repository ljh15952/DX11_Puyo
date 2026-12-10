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

	std::shared_ptr<Sound> ResourceCache::GetSound(const std::wstring& path)
	{
		if (auto it = m_sounds.find(path); it != m_sounds.end())
			return it->second;

		auto sound = std::make_shared<Sound>();
		if (!sound->Load(path))
			return nullptr;

		Log::Info("사운드 로드: {}", ToUtf8(path));
		m_sounds.emplace(path, sound);
		return sound;
	}

	namespace {
		// 텍스처 표·사운드 표에 똑같은 일을 하려고 함수 템플릿으로 한 번만 쓴다
		//  Map 자리에 어떤 unordered_map 이 와도 된다 (값이 shared_ptr 이기만 하면)
		//  kind = 로그에 찍을 이름 ("텍스처" / "사운드")
		template <class Map>
		void EraseUnused(Map& map, std::string_view kind)
		{
			// std::erase_if (C++20): 조건이 true 인 원소를 전부 지운다
			// 예전에는 반복자를 돌리며 it = erase(it) 를 직접 써야 했다 (실수하기 쉬운 코드)
			// const auto& entry: "제네릭 람다". auto 인자 = 타입을 컴파일러가 채워 준다
			// [kind]: 바깥 변수 kind 를 람다 안으로 복사해 들고 간다 (캡처)
			std::erase_if(map, [kind](const auto& entry)
				{
					// 구조화 바인딩 (C++17): pair 를 이름 붙은 두 변수로 풀기
					const auto& [path, resource] = entry;

					// use_count() == 1 → 들고 있는 것이 캐시 자신뿐
					if (resource.use_count() != 1)
						return false;
					Log::Info("{} 해제: {}", kind, ToUtf8(path));
					return true; // 맵에서 빠지는 순간 카운트 0 → 소멸
				});
		}
	}
	void ResourceCache::ReleaseUnused()
	{
		EraseUnused(m_textures, "텍스처");
		// 재생 중인 소리는 Audio 도 shared_ptr 를 들고 있어서(use_count 2 이상) 여기서 지워지지 않는다
		EraseUnused(m_sounds, "사운드");
	}
}