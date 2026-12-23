#pragma once
// ---------------------------------------------------------------
// 묶음 헤더(umbrella header): 게임 쪽은 이 한 줄로 엔진 전체를 쓴다
// 엔진 "내부" .cpp 에서는 쓰지 않는다
// 엔진 안에서 이걸 include 하면 순환 include 가 되기 쉽고,
// 헤더 하나를 고쳐도 엔진 전체가 다시 컴파일된다 → 엔진 안은 지금처럼 필요한 것만
// Sprite\SpriteShader.h 는 넣지 않는다: 셰이더 소스 문자열이라 엔진 내부 전용
// ---------------------------------------------------------------
#include "Math\MathTypes.h"
#include "Util\StringUtil.h"
#include "Log\Log.h"
#include "Timer\Timer.h"
#include "Input\Input.h"
#include "Window\Window.h"
#include "Graphics\Graphics.h"
#include "Texture\Texture.h"
#include "Sprite\SpriteRenderer.h"
#include "Font\BitmapFont.h"
#include "Resource\ResourceCache.h"
#include "Scene\Scene.h"
#include "App\App.h"
#include "UI\Button.h"
#include "UI\Menu.h"
#include "Audio\Sound.h"
#include "Audio\Audio.h"
#include "Util\Paths.h"
#include "Save\SaveData.h"
#include "Action\Easing.h"
#include "Action\Action.h"
#include "Action\ActionManager.h"
#include "Util\FileUtil.h"