#include "data/CsvLoader.h"
#include "data/HospitalStore.h"
#include "search/SearchService.h"
#include "ui/ConsoleUI.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
#define CHECK(condition) \
  do { if (!(condition)) throw std::runtime_error(#condition); } while (false)

void testSearchFlow(const SearchService& service) {
  const auto byId = service.search({"a1100011", "", "", ""});
  CHECK(byId.matchType == MatchType::ExactId);
  CHECK(byId.candidateCount == 1 && byId.hospitals.size() == 1);
  CHECK(byId.hospitals[0].id == "A1100011");

  const auto filtered = service.search(
      {"", "영등포구", "종합병원", "지역응급의료센터"});
  CHECK(filtered.matchType == MatchType::All && filtered.candidateCount == 77);
  CHECK(filtered.hospitals.size() == 3);
  CHECK(filtered.hospitals[0].id == "A1100011");
  CHECK(filtered.hospitals[1].id == "A1100054");
  CHECK(filtered.hospitals[2].id == "A1100055");

  const auto excluded = service.search({"A1100011", "관악구", "", ""});
  CHECK(excluded.candidateCount == 1 && excluded.hospitals.empty());

  // CSV에서 역순인 동명 병원 두 곳이 HPID 기준으로 정렬됩니다.
  const auto tied = service.search({"베스티안", "", "", ""});
  CHECK(tied.matchType == MatchType::PartialName);
  CHECK(tied.candidateCount == 2 && tied.hospitals.size() == 2);
  CHECK(tied.hospitals[0].name == tied.hospitals[1].name);
  CHECK(tied.hospitals[0].id == "A1100018");
  CHECK(tied.hospitals[1].id == "A1122381");
}

void testConsoleFlow(const SearchService& service) {
  std::istringstream input("a1100011\n영등포구\n종합병원\n지역응급의료센터\n1\n\nn\n");
  std::ostringstream output;
  ConsoleUI ui(service, input, output);
  ui.run();
  const std::string text = output.str();
  CHECK(text.find("HPID 일치, 후보 1곳") != std::string::npos);
  CHECK(text.find("검색 결과 1건") != std::string::npos);
  CHECK(text.find("(A1100011)") != std::string::npos);
  CHECK(text.find("프로그램을 종료합니다") != std::string::npos);
}
}  // namespace

int main() {
  try {
    const auto csv = CsvLoader::loadFile(
        std::string(EMERGENCY_DATA_DIR) + "/서울시 응급실 위치정보.csv");
    CHECK(csv.ok && csv.skipped.empty() && csv.hospitals.size() == 77);
    HospitalStore store;
    CHECK(store.addAll(csv.hospitals) == 77);
    const SearchService service(store);
    testSearchFlow(service);
    testConsoleFlow(service);
    std::cout << "[PASS] CSV -> store -> search -> filter -> sort -> console\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "[FAIL] " << error.what() << '\n';
    return 1;
  }
}
