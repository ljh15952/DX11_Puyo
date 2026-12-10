#include "pch.h"
#include "GameScene.h"
#include "1. Scene\ResultScene\ResultScene.h"
#include "1. Scene\PauseScene\PauseScene.h"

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
#endif

	// 지정 초기화(designated initializer): { .이름 = 값, ... }
	// ※ 선언 순서대로 써야 한다
	PlayerInput playerInput{
		.left = input.IsPressed(VK_LEFT),
		.right = input.IsPressed(VK_RIGHT),
		.rotateCW = input.IsPressed('X'),
		.rotateCCW = input.IsPressed('Z'),
		.softDrop = input.IsDown(VK_DOWN),
	};

	// 키를 "누른 순간" 에 소리 (벽에 막혀 실제로는 안 움직여도 난다. 간단한 버전)
	if (playerInput.left || playerInput.right)
		GetAudio().Play(m_seMove, 0.6f);
	if (playerInput.rotateCW || playerInput.rotateCCW)
		GetAudio().Play(m_seRotate);

	m_logic.Update(dt, playerInput);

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
