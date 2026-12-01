#include "../common/advent_of_code.hpp"
#include "../common/configuration.h"

Output day_2026_01(const std::vector<std::string> & lines, const DayExtraInfo &);
Output day_2026_02(const std::vector<std::string> & lines, const DayExtraInfo &) __attribute__ ((weak));
Output day_2026_03(const std::vector<std::string> & lines, const DayExtraInfo &) __attribute__ ((weak));
Output day_2026_04(const std::vector<std::string> & lines, const DayExtraInfo &) __attribute__ ((weak));
Output day_2026_05(const std::vector<std::string> & lines, const DayExtraInfo &) __attribute__ ((weak));
Output day_2026_06(const std::vector<std::string> & lines, const DayExtraInfo &) __attribute__ ((weak));
Output day_2026_07(const std::vector<std::string> & lines, const DayExtraInfo &) __attribute__ ((weak));
Output day_2026_08(const std::vector<std::string> & lines, const DayExtraInfo &) __attribute__ ((weak));
Output day_2026_09(const std::vector<std::string> & lines, const DayExtraInfo &) __attribute__ ((weak));
Output day_2026_10(const std::vector<std::string> & lines, const DayExtraInfo &) __attribute__ ((weak));
Output day_2026_11(const std::vector<std::string> & lines, const DayExtraInfo &) __attribute__ ((weak));
Output day_2026_12(const std::vector<std::string> & lines, const DayExtraInfo &) __attribute__ ((weak));

static constexpr std::array<DayEntryPoint *, 25> days_2026 {
  &day_2026_01, &day_2026_02, &day_2026_03, &day_2026_04, &day_2026_05,
  &day_2026_06, &day_2026_07, &day_2026_08, &day_2026_09, &day_2026_10,
  &day_2026_11, &day_2026_12,
  nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, nullptr, nullptr,
  nullptr, nullptr, nullptr, nullptr, nullptr
};

int main(int argc, const char * argv[]) {
  run_aoc(days_2026, argc, argv);
  return 0;
}
