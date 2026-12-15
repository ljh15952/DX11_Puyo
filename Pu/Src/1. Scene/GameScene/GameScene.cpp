#include "pch.h"
#include "GameScene.h"
#include "1. Scene\ResultScene\ResultScene.h"
#include "1. Scene\PauseScene\PauseScene.h"

namespace {
	// 좌우 이동 키 반복: 0.15초 꾹 누르면 그 뒤로 0.05초(3틱)마다 1칸
	//  메뉴(엔진 기본 0.25초)보다 짧게: 뿌요는 빨리 옮겨야 하는 게임이라
	//  손맛은 이 두 숫자로 조절한다 (delay 를 너무 줄이면 톡 친 것이 2칸 가 버린다)
	constexpr float kMoveRepeatDelay = 0.15f;
	constexpr float kMoveRepeatInterval = 0.05f;
}

bool GameScene::OnEnter()
{
	if (!m_view.Load(GetResources()))
		return false;

	auto& res = GetResources();
	m_seMove = res.GetSound(L"Assets/Sounds/step.wav");
	m_seRotate = res.GetSound(L"Assets/Sounds/swing.wav");
	m_sePop = res.GetSound(L"Assets/Sounds/hit.wav");

	m_logic.Start();
	return true;
}

void GameScene::Update(float dt)
{
	const auto& input = GetInput();

	if (input.IsPressed(VK_ESCAPE))
	{
		PushScene<PauseScene>(); // Change 가 아니라 Push
		return;
	}

#ifdef _DEBUG
	if (input.IsPressed(VK_F1))
		m_logic.LoadTestBoard();
	// F8 = 일부러 크래시 (크래시 덤프 확인용. Ctrl+F5 로 실행해야 덤프가 남는다)
	//  volatile: "이 읽기·쓰기를 없애지 마라" → 컴파일러가 쓸모없는 코드라고 지워 버리지 못하게
	//  (F12 는 디버거가 쓰는 키라 피했다)
	if (input.IsPressed(VK_F8)) {
		volatile int* crash = nullptr;
		*crash = 0;   // 주소 0 에 쓰기 → 접근 위반(0xC0000005)
	}

#endif


	// 지정 초기화(designated initializer): { .이름 = 값, ... }
	// ※ 선언 순서대로 써야 한다
	PlayerInput playerInput{
		.left = input.IsRepeated(VK_LEFT, kMoveRepeatDelay, kMoveRepeatInterval),
		.right = input.IsRepeated(VK_RIGHT, kMoveRepeatDelay, kMoveRepeatInterval),
		.rotateCW = input.IsPressed('X'),
		.rotateCCW = input.IsPressed('Z'),
		.softDrop = input.IsDown(VK_DOWN),
	};

	if (playerInput.rotateCW || playerInput.rotateCCW)
		GetAudio().Play(m_seRotate);

	// 이동 소리는 "실제로 움직였을 때만"
	//  키 반복이 생겨서, 벽에 대고 꾹 누르면 0.05초마다 소리가 나 버린다 → Update 앞뒤의 x 를 비교
	const int xBefore = m_logic.GetPair().x;

	m_logic.Update(dt, playerInput);

	if ((playerInput.left || playerInput.right) && m_logic.GetPair().x != xBefore)
		GetAudio().Play(m_seMove, 0.6f);

	// 연쇄 수가 늘었다 = 방금 뿌요가 터졌다
	//  연쇄가 높을수록 높은 음: 1연쇄 1.0배, 2연쇄 1.1배, 3연쇄 1.2배 ... (Audio 가 2배에서 자른다)
	const int chain = m_logic.GetChain();
	if (chain > m_lastChain)
		GetAudio().Play(m_sePop, 1.0f, 1.0f + 0.1f * static_cast<float>(chain - 1));
	m_lastChain = chain;

	m_view.Update(GetTotalTime(), input.IsDown(VK_SPACE));

	if (m_logic.IsGameOver())
	{
		// 연출 시간: 바로 넘기면 "왜 졌는지" 볼 틈이 없다. Enter 로 건너뛸 수 있게
		constexpr float kGameOverWait = 2.0f;
		m_gameOverTimer += dt;
		if (m_gameOverTimer >= kGameOverWait || input.IsPressed(VK_RETURN))
			ChangeScene<ResultScene>(m_logic.GetScore(), m_logic.GetMaxChain());   // 인자는 ResultScene 생성자로 그대로 전달
	}
}

void GameScene::Draw(Engine::SpriteRenderer& renderer)
{
	m_view.Draw(renderer, m_logic);
}
