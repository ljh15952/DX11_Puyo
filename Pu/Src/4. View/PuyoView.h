#pragma once
#include "Texture\Texture.h"
#include "Font\BitmapFont.h"

// 전방 선언 : 참조로만 받으므로 include 불필요
namespace Engine { class SpriteRenderer; class ResourceCache; }   // namespace 안 클래스의 전방 선언
class PuyoLogic;

// ---------------------------------------------------------------
// PuyoLogic 을 "보여 주기만" 한다. 로직을 바꾸지 않는다 (Draw 가 const 참조로 받음)
//  보드 위치(origin)를 가진다 → 2P 는 View 를 하나 더 만들어 오른쪽에 두면 된다
// ---------------------------------------------------------------

class PuyoView {

public:
	bool Load(Engine::ResourceCache& resources);
	// origin = 보드 왼쪽 위 (픽셀)
	void SetOrigin(Engine::Vec2 origin) { m_origin = origin; }

	// 얼굴(깜빡임·웃음)은 "보이는 것" 이라 View 가 관리. happy = 스페이스를 누르고 있는가
	void Update(float totalTime, bool happy);

	// const 멤버 함수: Draw 가 View 자신도 안 바꾼다
	void Draw(Engine::SpriteRenderer& renderer, const PuyoLogic& logic) const;

private:
	std::shared_ptr<Engine::Texture> m_sheet;
	Engine::BitmapFont m_font;
	Engine::Vec2 m_origin{ 280.0f, 60.0f }; // x = (800 - 6*40) / 2
	int m_face = 0;

};