#include "SaveData.h"
#include <charconv>       // std::from_chars
#include <format>
#include <fstream>
#include <system_error>   // std::error_code
#include "Log\Log.h"
#include "Util\StringUtil.h"

namespace Engine {

	namespace {
		// 문자열 → 숫자 (int 든 float 든 같은 코드) → 함수 템플릿 하나로
		//  std::from_chars: 예외를 던지지 않고, 로캘(나라별 소수점 표기 "1,5")에 흔들리지 않는다
		//   stoi  → 실패하면 예외
		//   atoi  → 실패해도 0 을 돌려줘서 "진짜 0" 과 구별이 안 된다
		template<class T>
		T ParseOr(const std::string& text, T fallback) {
			T value{};
			const char* first = text.data();
			const char* last = text.data() + text.size();

			// 구조화 바인딩: 결과 구조체 { 멈춘 위치, 에러 코드 } 를 두 변수로
			const auto [ptr, ec] = std::from_chars(first, last, value);
			if (ec != std::errc{} || ptr != last)
				return fallback; // 숫자가 아니다("abc") / 뒤에 찌꺼기("12x") / 범위 초과
			return value;
		}
	}

	bool SaveData::Load(const std::filesystem::path& path) {

		m_path = path;
		m_values.clear();
		m_dirty = false;

		// std::error_code 를 넘기는 판 = 실패해도 예외 대신 ec 에 기록
		//  (filesystem 함수는 대부분 "예외 판" 과 "ec 판" 이 둘 다 있다. 이 엔진은 예외를 안 쓴다)
		std::error_code ec;
		if (!std::filesystem::exists(path, ec)) {
			Log::Info("저장 파일 없음 → 첫 실행: {}", ToUtf8(path.wstring()));
			return true;   // 에러가 아니다
		}

		std::ifstream file(path);   // 텍스트 모드: \r\n 이 \n 으로 바뀌어 들어온다
		if (!file) {
			Log::Error("저장 파일을 열 수 없음: {}", ToUtf8(path.wstring()));
			return false;
		}

		std::string line;
		while (std::getline(file, line)) {   // 한 줄씩 (줄 끝 \n 은 빠진 채로)
			if (line.empty() || line.front() == '#')
				continue;   // 빈 줄·주석 → 손으로 메모를 적어 둘 수 있다

			const size_t eq = line.find('=');
			if (eq == std::string::npos)
				continue;   // '=' 없는 줄은 무시 (깨진 줄 하나 때문에 전부 버리지 않는다)

			// 첫 '=' 앞 = 키, 뒤 = 값 (값 안에 '=' 가 있어도 된다)
			m_values[line.substr(0, eq)] = line.substr(eq + 1);
		}

		Log::Info("저장 데이터 로드: {} ({}개)", ToUtf8(path.wstring()), m_values.size());
		return true;

	}

	bool SaveData::Save()
	{
		if (!m_dirty)
			return true;   // 바뀐 게 없으면 디스크를 건드리지 않는다

		if (m_path.empty()) {
			Log::Error("SaveData: Load 로 경로를 정하기 전에 Save");
			return false;
		}

		// 첫 저장이면 폴더부터 (%APPDATA%\Puyo). 이미 있으면 아무것도 안 한다
		std::error_code ec;
		if (m_path.has_parent_path())
			std::filesystem::create_directories(m_path.parent_path(), ec);

		// ① 임시 파일에 전부 쓴다
		//  path 의 += 는 "글자 이어 붙이기" (save.ini → save.ini.tmp)
		//  path 의 /  는 "폴더 한 단계 아래" (Puyo / save.ini → Puyo\save.ini)
		std::filesystem::path temp = m_path;
		temp += L".tmp";
		{
			std::ofstream file(temp, std::ios::trunc);   // trunc: 있던 내용을 지우고 처음부터
			if (!file) {
				Log::Error("저장 실패 (임시 파일 열기): {}", ToUtf8(temp.wstring()));
				return false;
			}
			// 구조화 바인딩으로 map 의 (키, 값) 쌍을 풀어 한 줄씩
			for (const auto& [key, value] : m_values)
				file << key << '=' << value << '\n';

			// close 해야 버퍼가 디스크로 다 나간다 → 그 뒤의 상태로 "디스크 꽉 참" 같은 실패를 안다
			file.close();
			if (!file) {
				Log::Error("저장 실패 (쓰기): {}", ToUtf8(temp.wstring()));
				return false;
			}
		}

		// ② 다 쓴 뒤에 진짜 파일과 바꿔치기 (rename 은 대상이 있으면 덮어쓴다)
		//  쓰는 도중 꺼지거나 죽어도 진짜 파일은 예전 그대로 → "반쯤 쓰다 만 세이브" 가 생기지 않는다
		std::filesystem::rename(temp, m_path, ec);
		if (ec) {
			// ec.message() 는 이 PC 의 코드 페이지(CP932) 문자열 → UTF-8 로그에 맞게 변환
			Log::Error("저장 실패 (바꿔치기): {}", AnsiToUtf8(ec.message()));
			return false;
		}

		m_dirty = false;
		Log::Info("저장: {}", ToUtf8(m_path.wstring()));
		return true;
	}

	int SaveData::GetInt(std::string_view key, int defaultValue) const
	{
		const auto it = m_values.find(key);   // 투명 비교 덕에 string_view 로 바로 찾는다
		return it != m_values.end() ? ParseOr(it->second, defaultValue) : defaultValue;
	}

	float SaveData::GetFloat(std::string_view key, float defaultValue) const
	{
		const auto it = m_values.find(key);
		return it != m_values.end() ? ParseOr(it->second, defaultValue) : defaultValue;
	}

	std::string SaveData::GetString(std::string_view key, std::string_view defaultValue) const
	{
		const auto it = m_values.find(key);
		return it != m_values.end() ? it->second : std::string(defaultValue);
	}

	bool SaveData::Has(std::string_view key) const
	{
		return m_values.contains(key);   // C++20. 예전에는 find(key) != end()
	}

	void SaveData::SetInt(std::string_view key, int value)
	{
		SetString(key, std::to_string(value));
	}

	void SaveData::SetFloat(std::string_view key, float value)
	{
		// format("{}", float) = 다시 읽었을 때 똑같은 값이 되는 "가장 짧은" 표기 (0.1f → "0.1")
		//  to_string 은 소수점 6자리 고정 (0.1f → "0.100000", 1e-7f → "0.000000" 으로 값이 사라진다)
		SetString(key, std::format("{}", value));
	}

	void SaveData::SetString(std::string_view key, std::string_view value)
	{
		// 한 줄 = 한 쌍 형식이라, 줄바꿈이 섞이면 다음 Load 때 엉뚱한 쌍으로 읽힌다 → 막는다
		//  find_first_of("...") = 이 글자들 중 하나라도 있으면 그 위치, 없으면 npos
		constexpr auto npos = std::string_view::npos;
		if (key.empty() || key.front() == '#'
			|| key.find_first_of("=\r\n") != npos
			|| value.find_first_of("\r\n") != npos) {
			Log::Error("SaveData: 저장할 수 없는 키/값 (키: {})", key);
			return;
		}

		if (const auto it = m_values.find(key); it != m_values.end()) {
			if (it->second == value)
				return;   // 같은 값 → 바뀐 게 없다 (dirty 로 만들지 않는다)
			it->second = value;
		}
		else {
			m_values.emplace(key, value);   // string_view → std::string 은 emplace 가 알아서 만든다
		}
		m_dirty = true;
	}

	void SaveData::Remove(std::string_view key)
	{
		if (const auto it = m_values.find(key); it != m_values.end()) {
			m_values.erase(it);
			m_dirty = true;
		}
	}

}