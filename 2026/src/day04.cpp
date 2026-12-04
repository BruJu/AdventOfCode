#include "../../common/advent_of_code.hpp"
#include <vector>
#include <span>
#include <utility>
#include <regex>
#include <ranges>
#include <algorithm>
#include <map>
#include <set>
#include <cstring>
#include <deque>

// https://adventofcode.com/2026/day/4

static constexpr std::string colors = "roygbv";




long long int do_part_a(const std::string & s) {
  if (s.size() == 0) return 0;
  if (std::ranges::all_of(s, [](char c) { return c == '?'; })) {
    return 1;
  }

  constexpr auto fill_next = [](const std::string & previous, char new_symbol, std::deque<std::string> & out) {
    if (new_symbol != '?') {
      out.emplace_back(previous);
      out.back() += new_symbol;
    } else {
      for (char next_symbol : colors) {
        out.emplace_back(previous);
        out.back() += next_symbol;
      }
    }
  };

  constexpr auto is_valid_solution = [] (const std::string & candidate, const std::string & s) {
    for (size_t i = 0; i != s.size(); ++i) {
      const char printer_letter = candidate[i % candidate.size()];
      if (s[i] != '?' && printer_letter != s[i]) {
        return false;
      }
    }
    return true;
  };
  
  std::deque<std::string> to_explore;
  fill_next("", s[0], to_explore);

  while (true) {
    if (to_explore.empty()) {
      return -1;
    }

    std::string candidate = to_explore.front();
    to_explore.pop_front();

    if (candidate.size() > s.size()) {
      return -2;
    }

    // Is solution ?
    if (is_valid_solution(candidate, s)) {
      return candidate.size();
    }

    // No, generate potentials new solutions
    if (candidate.size() < s.size()) {
      fill_next(candidate, s[candidate.size()], to_explore);
    }
  }
}


long long int do_part_b(const std::string & s) {
  if (s.size() == 0) return 0;

  // Instead of having a list of candidates, we keep the ? in the printer.
  // We replace locally the ? the first time we need to assign it to a value.

  constexpr auto is_valid_solution = [] (std::string candidate, const std::string & s) {
    for (size_t i = 0; i != s.size(); ++i) {
      char & printer_letter = candidate[i % candidate.size()];

      if (s[i] == '?') {
        continue;
      } else if (printer_letter == '?') {
        printer_letter = s[i];
      } else if (printer_letter != s[i]) {
        return false;
      }
    }
    return true;
  };
  
  std::string candidate = "";
  candidate += s[0];

  while (true) {
    if (candidate.size() > s.size()) {
      return -2;
    }

    // Is solution ?
    if (is_valid_solution(candidate, s)) {
      return candidate.size();
    }

    // No, generate potentials new solutions
    if (candidate.size() < s.size()) {
      candidate += s[candidate.size()];
    }
  }
}

Output day_2026_04(const std::vector<std::string> & lines, const DayExtraInfo &) {
  long long int part_a = 0;
  std::string all;

  for (const std::string & line : lines) {
    part_a += do_part_a(line);

    all += line;
  }

  long long int part_b = do_part_b(all);

  return Output(part_a, part_b);
}

