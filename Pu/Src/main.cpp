#include <Windows.h>
#include <memory>
#include "App\App.h"
#include "..\Src\1. Scene\TitleScene\TitleScene.h"

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    Engine::App app;
    if (!app.Init(L"Puyo", 800, 600))
        return -1;

    // std::make_unique<T>(): new T 를 해서 unique_ptr 로 감싸 준다 (new 를 직접 쓰지 않는 현대 C++ 관례)
    //  unique_ptr<GameScene> → unique_ptr<Scene> 으로 자동 변환된다 (자식 → 부모 포인터는 OK)
    return app.Run(std::make_unique<TitleScene>());
}