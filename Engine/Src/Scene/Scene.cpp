#include "Scene.h"
#include "App\App.h"

namespace Engine {

	// 전부 "App 에게 그대로 전달" 위임(delegation)함수
	const Input& Scene::GetInput() const { return m_app->GetInput(); }
	ResourceCache& Scene::GetResources() const { return m_app->GetResources(); }
	float Scene::GetTotalTime() const { return m_app->GetTotalTime(); }

    Vec2 Scene::GetScreenSize() const
    {
        // int → float 변환을 여기 한 곳에서. 씬마다 static_cast 를 쓸 필요가 없어진다
        return Vec2{ static_cast<float>(m_app->GetWidth()), static_cast<float>(m_app->GetHeight()) };
    }

    void Scene::PopScene() { m_app->PopScene(); }
    void Scene::Quit() { m_app->Quit(); }

    void Scene::RequestChange(std::unique_ptr<Scene> next) { m_app->ChangeScene(std::move(next)); }
    void Scene::RequestPush(std::unique_ptr<Scene> next) { m_app->PushScene(std::move(next)); }
    Audio& Scene::GetAudio() const { return m_app->GetAudio(); }
    SaveData& Scene::GetSave() const { return m_app->GetSave(); }

}