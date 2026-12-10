#include "Audio.h"
#include <algorithm>   // std::clamp
#include "Audio\Sound.h"
#include "Log\Log.h"

#pragma comment(lib, "xaudio2.lib")

namespace Engine {

	Audio::~Audio() {
		// 없애는 순서가 중요: 소스 보이스 → 마스터링 보이스 → 엔진
		//  (소스가 아직 마스터링으로 소리를 보내는 중인데 마스터링부터 없애면 안 된다)

		for (const auto& playing : m_playing) 
			playing.voice->DestroyVoice(); // 재생 중이어도 OK. 오디오 스레드가 손을 뗄 때까지 기다렸다가 없앤다
		m_playing.clear();

		if (m_master) {
			m_master->DestroyVoice();
			m_master = nullptr;
		}
		// m_xaudio 는 ComPtr → 이 소멸자가 끝난 뒤 멤버 소멸 때 자동 Release
		
	}

	void Audio::Init() {
		// XAudio2Create: 엔진 생성. 이때 소리를 섞어 내보내는 오디오 스레드가 만들어진다
		HRESULT hr = XAudio2Create(&m_xaudio, 0, XAUDIO2_DEFAULT_PROCESSOR);
		if (FAILED(hr)) {
			Log::Warn("XAudio2Create 실패 (0x{:08X}) → 무음 모드", static_cast<unsigned>(hr));
			return;
		}

		// 기본 출력 장치(스피커·헤드폰)로 가는 마스터링 보이스
		//  오디오 장치가 하나도 없는 PC 에서는 여기서 실패한다
		hr = m_xaudio->CreateMasteringVoice(&m_master);
		if (FAILED(hr)) {
			Log::Warn("오디오 장치 없음 (0x{:08X}) → 무음 모드", static_cast<unsigned>(hr));
			m_xaudio.Reset();   // 엔진도 버린다 → 이후 Play 는 아무것도 안 한다
			return;
		}
		Log::Info("Audio 초기화");

	}

	void Audio::Play(const std::shared_ptr<Sound>& sound, float volume, float pitch) {

		if (!m_xaudio || !sound)
			return;   // 무음 모드거나 로드에 실패한 소리 → 조용히 무시 (소리 때문에 게임이 멈추면 안 된다)

		// 소스 보이스를 소리 형식(채널 수·샘플레이트·비트)에 맞춰 만든다
		//  같은 소리를 겹쳐 내려면 보이스가 여러 개 필요 → 재생할 때마다 하나 만들고, 끝나면 Update 에서 없앤다
		IXAudio2SourceVoice* voice = nullptr;
		if (FAILED(m_xaudio->CreateSourceVoice(&voice, &sound->GetFormat())))
			return;

		// XAUDIO2_BUFFER: "이 메모리를 재생해라" 주문서
		//  ★ XAudio2 는 데이터를 복사하지 않고 이 주소를 오디오 스레드에서 직접 읽는다
		//    → 재생이 끝날 때까지 메모리가 살아 있어야 한다
		//    그래서 m_playing 에 shared_ptr 를 함께 넣는다. 재생 도중 씬이 바뀌어
		//    ResourceCache::ReleaseUnused 가 돌아도 use_count 가 2 이상이라 해제되지 않는다
		XAUDIO2_BUFFER buffer{};
		buffer.AudioBytes = static_cast<UINT32>(sound->GetData().size());
		buffer.pAudioData = sound->GetData().data();
		buffer.Flags = XAUDIO2_END_OF_STREAM;   // 이 버퍼가 마지막 → 다 재생하면 끝

		voice->SetVolume(volume);
		// 허용 범위 밖이면 실패하므로 잘라서 넘긴다 (기본 최대 2배)
		voice->SetFrequencyRatio(std::clamp(pitch, XAUDIO2_MIN_FREQ_RATIO, XAUDIO2_DEFAULT_FREQ_RATIO));
		voice->SubmitSourceBuffer(&buffer);
		voice->Start();

		m_playing.push_back({ voice, sound });

	}

	void Audio::Update()
	{
		// 큐에 남은 버퍼가 0 = 재생이 끝났다 → 보이스를 없애고 목록에서 뺀다
		std::erase_if(m_playing, [](const Playing& playing)
			{
				XAUDIO2_VOICE_STATE state{};
				// NOSAMPLESPLAYED: "지금까지 몇 샘플 재생했나" 계산을 생략 → 가볍다
				playing.voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
				if (state.BuffersQueued > 0)
					return false;   // 아직 재생 중

				playing.voice->DestroyVoice();
				return true;   // 목록에서 빠지며 shared_ptr 카운트 -1
			});
	}

	void Audio::SetMasterVolume(float volume)
	{
		if (m_master)
			m_master->SetVolume(volume);
	}

}