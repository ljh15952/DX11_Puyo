#pragma once
#include <memory>
#include <vector>
#include <wrl/client.h>   // Microsoft::WRL::ComPtr
#include <xaudio2.h>      // Windows 10 부터 OS 에 들어 있는 오디오 API (별도 설치 불필요)

namespace Engine {

	class Sound;

	// ---------------------------------------------------------------
	// XAudio2 로 효과음을 낸다
	//
	// ■ 그래픽과 다른 점: 소리는 "별도 스레드" 에서 흐른다
	//   Play() 는 "재생 시작" 만 하고 바로 돌아온다. 게임 루프가 잠깐 멈춰도 소리는 이어진다
	//
	// ■ XAudio2 의 3층 구조
	//   IXAudio2               엔진 본체 (COM 객체 → ComPtr)
	//   IXAudio2MasteringVoice 최종 출력 = 스피커. 모든 소리가 여기로 섞여 들어간다
	//   IXAudio2SourceVoice    소리 하나를 내는 "입". 동시에 3개 울리려면 3개 필요
	//   (보이스는 COM 객체가 아니다 → Release 가 아니라 DestroyVoice 로 없앤다)
	//
	// ■ 오디오 장치가 없어도(무음 모드) 게임은 돌아가야 한다 → Init 은 실패를 돌려주지 않는다
	// ---------------------------------------------------------------

	class Audio {
		
	public:
		Audio() = default;
		~Audio();
		Audio(const Audio&) = delete;
		Audio& operator=(const Audio&) = delete;

		void Init(); // 실패하면 경고 로그만 남기고 무음 모드
		void Update(); // 매 프레임: 다 끝난 소리의 보이스를 정리

		// volume: 0 ~ 1 (그 이상은 증폭)
		// pitch : 재생 속도 배율. 1 = 원래, 2 = 한 옥타브 위(+2배 빠르게), 0.5 = 한 옥타브 아래
		void Play(const std::shared_ptr<Sound>& sound, float volume = 1.0f, float pitch = 1.0f);
		void SetMasterVolume(float volume);   // 전체 음량

	private:
		// 재생 중인 소리 1개 = 보이스 + 그 소리 데이터의 소유권
		struct Playing {
			IXAudio2SourceVoice* voice = nullptr;
			std::shared_ptr<Sound> sound;   // 재생이 끝날 때까지 데이터를 살려 둔다 (Play 의 주석 참고)
		};

		Microsoft::WRL::ComPtr<IXAudio2> m_xaudio;   // nullptr = 무음 모드
		IXAudio2MasteringVoice* m_master = nullptr;
		std::vector<Playing> m_playing;
	};


}