#pragma once
#include <Windows.h>   // WAVEFORMATEX (Windows.h → mmsystem.h → mmeapi.h 에 들어 있다)
#include <cstdint>
#include <string>
#include <vector>

namespace Engine {

	// ---------------------------------------------------------------
	// 소리 데이터 1개 (.wav 파일을 통째로 메모리에 올린 것)
	//  재생은 하지 않는다. 재생은 Audio 의 일 (Texture 가 그리지 않고 SpriteRenderer 가 그리는 것과 같은 분업)
	//
	// ■ WAV 파일 = "RIFF 청크" 구조
	//   [ "RIFF" | 전체 크기 | "WAVE" ]                 ← 12바이트 헤더
	//   [ "fmt " | 크기 | 형식: 채널 수·샘플레이트·비트 ] ← 청크
	//   [ "data" | 크기 | 소리 샘플들 ...           ]   ← 청크
	//   (그 밖의 청크 "LIST" 등이 끼어 있을 수 있다 → 모르는 청크는 크기만큼 건너뛴다)
	// ---------------------------------------------------------------

	class Sound {
	public:
		// PCM(압축 없는 WAV)만 지원. 실패하면 로그를 남기고 false
		bool Load(const std::wstring& path);
		
		const WAVEFORMATEX& GetFormat()const { return m_format; }
		const std::vector<std::uint8_t>& GetData() const { return m_data; }
	private:
		WAVEFORMATEX m_format{};          // 채널 수, 1초당 샘플 수(샘플레이트), 샘플 1개의 비트 수 ...
		std::vector<std::uint8_t> m_data; // 소리 샘플 (스피커 진동판 위치를 1초에 수만 번 찍은 숫자들)

	};

}