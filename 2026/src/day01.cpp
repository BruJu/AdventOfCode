#include "../../common/advent_of_code.hpp"
#include <vector>
#include <span>
#include <utility>
#include <regex>
#include <ranges>
#include <algorithm>
#include <map>

// https://adventofcode.com/2026/day/1

Output day_2026_01(const std::vector<std::string> & lines, const DayExtraInfo &) {

  std::map<int, unsigned int> occ;

  for (const auto & line : lines) {
    occ[std::stoi(line)] += 1;
  }

  std::vector<std::pair<unsigned int, int>> occ_lines;
  for (const auto & [key, val] : occ) {
    occ_lines.emplace_back(val, key);
  }

  std::sort(occ_lines.rbegin(), occ_lines.rend());

  long long int part_a = 1;
  long long int part_b = 1;

  for (size_t i = 0; i != 3; ++i) {
    part_a *= static_cast<long long int>(occ_lines[i].second);
    part_b *= static_cast<long long int>(occ_lines[occ_lines.size() - i - 1].second);
  }
  
  return Output(part_a, part_b);
}
