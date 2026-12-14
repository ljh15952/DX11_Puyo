#pragma once
#include <filesystem>
#include <functional>   // std::less
#include <map>
#include <string>
#include <string_view>

namespace Engine {

// ---------------------------------------------------------------
// 저장 데이터: "이름 = 값" 쌍을 파일에 보관 (Cocos 의 UserDefault 와 같은 역할)
//   save.SetInt("highScore", 12345);
//   int best = save.GetInt("highScore", 0);   // 없으면 0
//   save.Save();
//
// 파일 모양 = 메모장으로 열어 읽고 고칠 수 있는 텍스트
//   bestChain=7
//   highScore=12345
//
// ■ 값은 전부 문자열로 들고 있다가 Get 할 때 숫자로 바꾼다
//   → 타입마다 표를 따로 둘 필요가 없고, 파일 형식도 한 가지
//
// ■ 게임 데이터의 "모양" 은 모른다 (하이스코어인지 볼륨인지) → 엔진에 둘 수 있다
// ---------------------------------------------------------------
	class SaveData {

	public:
		// 파일이 없으면 "첫 실행" → 빈 데이터로 성공
		// 경로는 기억해 두었다가 Save 때 쓴다
		bool Load(const std::filesystem::path& path);


		// 바뀐 것이 있을 때만 쓴다
		// 쓰다가 꺼져도 예전 파일은 멀쩡하다 (임시 파일에 다 쓴 뒤 바꿔치기)
		bool Save();

		// 없거나 숫자로 못 읽으면 defaultValue
		int GetInt(std::string_view key, int defaultValue = 0) const;
		float GetFloat(std::string_view key, float defaultValue = 0.0f) const;
		std::string GetString(std::string_view key, std::string_view defaultValue = {}) const;
		bool Has(std::string_view key) const;

		void SetInt(std::string_view key, int value);
		void SetFloat(std::string_view key, float value);
		void SetString(std::string_view key, std::string_view value);   // 키·값에 줄바꿈, 키에 '=' 는 불가
		void Remove(std::string_view key);

	private:
		// std::map: 키 순서대로 정렬 → 파일에 늘 같은 순서로 써진다 (unordered_map 은 순서가 들쭉날쭉)
		// std::less<> (투명 비교): find(string_view) 를 std::string 을 새로 만들지 않고 바로 비교한다
		//  그냥 map<string, string> 이면 find 에 string 만 받는다 → 찾을 때마다 문자열 복사
		std::map<std::string, std::string, std::less<>> m_values;
		std::filesystem::path m_path;
		bool m_dirty = false;   // 마지막 Load/Save 뒤로 바뀐 것이 있나
	};

}