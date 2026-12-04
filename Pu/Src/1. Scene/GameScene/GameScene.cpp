#include "GameScene.h"
#include "1. Scene\TitleScene\TitleScene.h"
#include "App\App.h"

bool GameScene::OnEnter(Engine::App& app)
{
	if (!m_view.Load(app.GetGraphics().GetDevice()))
		return false;
	m_logic.Start();
	return true;
}

void GameScene::Update(Engine::App& app, float dt)
{
	const auto& input = app.GetInput();

	if (input.IsPressed(VK_ESCAPE))
	{
		app.ChangeScene(std::make_unique<TitleScene>());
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
		app.ChangeScene(std::make_unique<TitleScene>());
}

void GameScene::Draw(Engine::App& /*app*/, Engine::SpriteRenderer& renderer)
{
	m_view.Draw(renderer, m_logic);
}
