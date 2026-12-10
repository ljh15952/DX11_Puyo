#pragma once
#include <memory>          // std::shared_ptr
#include <string>
#include <unordered_map>
#include "Texture\Texture.h"
#include "Audio\Sound.h"

namespace Engine {
	// ---------------------------------------------------------------
	// 에셋 캐시: "경로 → 텍스처" 표. 같은 경로는 한 번만 읽는다
	//
	// std::shared_ptr<T> = "여럿이 함께 소유하는" 스마트 포인터
	// unique_ptr 는 주인이 한 명(복사 불가). shared_ptr 는 복사할 수 있고,
	// 몇 명이 들고 있는지 세는 "참조 카운트(use_count)" 를 같이 가지고 다닌다
	// 복사될 때 +1, 복사본이 사라질 때 -1, 0 이 되는 순간 자동 delete
	// → 캐시 1 + 쓰는 씬 N 개가 같은 텍스처를 들고 있다가,
	// 마지막 사용자가 사라지면 그때 해제된다
	//
	// 왜 생 포인터(Texture*) 를 돌려주지 않나?
	// 생 포인터는 "지금 몇 명이 쓰는지" 알 수 없다 → 언제 지워도 되는지 판단 불가
	// ---------------------------------------------------------------

	class ResourceCache {
	public:
		ResourceCache() = default;
		ResourceCache(const ResourceCache&) = delete;
		ResourceCache& operator=(const ResourceCache&) = delete;

		// App 은 멤버로 캐시를 먼저 만들고 Graphics 는 Init 에서 준비되므로, 생성자 대신 Init 으로 받는다
		void Init(ID3D11Device* device) { m_device = device; }

		// 있으면 캐시된 것을, 없으면 읽어서 돌려준다. 실패하면 nullptr
		std::shared_ptr<Texture> GetTexture(const std::wstring& path);

		// 캐시만 들고 있는(= 아무 씬도 안 쓰는) 텍스처를 해제
		void ReleaseUnused();

		std::shared_ptr<Sound> GetSound(const std::wstring& path);

	private:
		ID3D11Device* m_device = nullptr;

		// unordered_map: 해시 테이블. 키로 찾기가 평균 O(1)
		// (std::map 은 정렬된 트리라 O(log n). 순서가 필요 없으면 이쪽)
		// 키는 "글자 그대로" 비교한다 → L"Assets/a.png" 와 L"Assets\\a.png" 는 다른 키
		std::unordered_map<std::wstring, std::shared_ptr<Texture>> m_textures;

		std::unordered_map<std::wstring, std::shared_ptr<Sound>> m_sounds;
	};

}