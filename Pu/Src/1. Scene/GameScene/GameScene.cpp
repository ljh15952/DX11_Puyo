#include "GameScene.h"
#include "1. Scene\TitleScene\TitleScene.h"
#include "1. Scene\ResultScene\ResultScene.h"
#include "App\App.h"
#include "1. Scene\PauseScene\PauseScene.h"

bool GameScene::OnEnter(Engine::App& app)
{
	if (!m_view.Load(app.GetResources()))
		return false;
	m_logic.Start();
	return true;
}

void GameScene::Update(Engine::App& app, float dt)
{
	const auto& input = app.GetInput();

	if (input.IsPressed(VK_ESCAPE))
	{
		app.PushScene(std::make_unique<PauseScene>()); // Change 가 아니라 Push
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

	m_logic.Update(dt, playerInput);
	m_view.Update(app.GetTotalTime(), input.IsDown(VK_SPACE));

	if (m_logic.IsGameOver())
	{
		// 연출 시간: 바로 넘기면 "왜 졌는지" 볼 틈이 없다. Enter 로 건너뛸 수 있게
		constexpr float kGameOverWait = 2.0f;
		m_gameOverTimer += dt;
		if (m_gameOverTimer >= kGameOverWait || input.IsPressed(VK_RETURN))
			app.ChangeScene(std::make_unique<ResultScene>(m_logic.GetScore(), m_logic.GetMaxChain()));
	}
}

void GameScene::Draw(Engine::App& /*app*/, Engine::SpriteRenderer& renderer)
{
	m_view.Draw(renderer, m_logic);
}
