#pragma once
#include "Texture\Texture.h"
#include "Font\BitmapFont.h"

// 전방 선언 : 참조로만 받으므로 include 불필요
namespace Engine { class SpriteRenderer; }   // namespace 안 클래스의 전방 선언
class PuyoLogic;

// ---------------------------------------------------------------
// PuyoLogic 을 "보여 주기만" 한다. 로직을 바꾸지 않는다 (Draw 가 const 참조로 받음)
//  보드 위치(origin)를 가진다 → 2P 는 View 를 하나 더 만들어 오른쪽에 두면 된다
// ---------------------------------------------------------------

class PuyoView {

public:
	bool Load(ID3D11Device* device);
	void SetOrigin(float x, float y) { m_originX = x; m_originY = y; }

	// 얼굴(깜빡임·웃음)은 "보이는 것" 이라 View 가 관리. happy = 스페이스를 누르고 있는가
	void Update(float totalTime, bool happy);

	// const 멤버 함수: Draw 가 View 자신도 안 바꾼다
	void Draw(Engine::SpriteRenderer& renderer, const PuyoLogic& logic) const;

private:
	Engine::Texture m_sheet;
	Engine::BitmapFont m_font;
	float m_originX = 280.0f; // (800 - 6*40) / 2
	float m_originY = 60.0f;
	int m_face = 0;

};