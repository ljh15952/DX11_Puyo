#include "Sound.h"
#include <algorithm>   // std::min
#include <cstring>     // std::memcmp, std::memcpy
#include <fstream>
#include <iterator>    // std::istreambuf_iterator
#include "Log\Log.h"
#include "Util\StringUtil.h"

namespace Engine {

	bool Sound::Load(const std::wstring& path) {
		// 1) 파일 전체를 바이트 배열로 읽는다
		//  std::ios::binary: 글자 변환(줄바꿈 \r\n → \n 등)을 하지 말고 바이트 그대로
		std::ifstream file(path, std::ios::binary);
		if (!file) {
			Log::Error("사운드 파일을 열 수 없음: {}", ToUtf8(path));
			return false;
		}

		// istreambuf_iterator: 파일을 "바이트를 하나씩 내놓는 반복자" 로 본다 → (처음, 끝) 범위로 vector 를 채운다
		const std::vector<std::uint8_t> bytes(
			(std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

		// 2) 헤더 확인: 0~3 = "RIFF", 8~11 = "WAVE"
		//  memcmp(a, b, n): 메모리 n 바이트 비교. 같으면 0
		if (bytes.size() < 12 ||
			std::memcmp(bytes.data(), "RIFF", 4) != 0 ||
			std::memcmp(bytes.data() + 8, "WAVE", 4) != 0) {
			Log::Error("WAV 파일이 아님: {}", ToUtf8(path));
			return false;
		}

		// 3) 청크를 차례로 훑는다: [ID 4바이트][크기 4바이트][내용 "크기" 바이트]
		bool hasFormat = false;
		size_t pos = 12;
		while (pos + 8 <= bytes.size()) {
			const std::uint8_t* id = bytes.data() + pos;

			// 4바이트 정수 읽기: 주소를 uint32_t* 로 바꿔 읽지 않고 memcpy 로 복사
			// (정렬이 안 맞는 주소를 정수 포인터로 읽는 것은 규칙 위반 → memcpy 가 안전한 표준 방법)
			// WAV 의 정수는 "리틀 엔디언"(작은 자리 바이트가 먼저). x86/x64 CPU 도 리틀 엔디언이라 그대로 맞는다
			std::uint32_t size = 0;
			std::memcpy(&size, bytes.data() + pos + 4, 4);

			const size_t body = pos + 8;   // 내용이 시작하는 위치
			if (body + size > bytes.size())
				break;   // 크기가 파일보다 크다 = 깨진 파일 → 여기까지 읽은 것으로 판단

			if (std::memcmp(id, "fmt ", 4) == 0) {

				// "fmt " 끝의 공백까지 4글자
				// PCM 의 fmt 는 16바이트, WAVEFORMATEX 는 18바이트(cbSize 포함) → 작은 쪽만큼만 복사
				std::memcpy(&m_format, bytes.data() + body, std::min<size_t>(size, sizeof(m_format)));
				hasFormat = true;

			}
			else if (std::memcmp(id, "data", 4) == 0) {
				m_data.assign(bytes.data() + body, bytes.data() + body + size);
			}

			// 다음 청크로. 크기가 홀수면 1바이트 채움(padding)이 붙어 있다
			//  (size & 1) = 홀수면 1, 짝수면 0
			pos = body + size + (size & 1);

		}

		if (!hasFormat || m_data.empty()) {
			Log::Error("WAV 에 fmt/data 청크가 없음: {}", ToUtf8(path));
			return false;
		}
		if (m_format.wFormatTag != WAVE_FORMAT_PCM) {
			Log::Error("PCM 이 아닌 WAV 는 지원하지 않음 (형식 {}): {}", m_format.wFormatTag, ToUtf8(path));
			return false;
		}
		m_format.cbSize = 0;   // PCM 은 "추가 정보 바이트 수" 가 0
		return true;

	}

}