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

// https://adventofcode.com/2026/day/2

Output day_2026_02(const std::vector<std::string> & lines, const DayExtraInfo &) {
  static constexpr const char * order = "roygbv";

  const std::string & instruction = lines[0];

  // Part A

  size_t current_pos = 0;
  long long int travelled = 0;

  for (char c : instruction) {
    if (c == order[current_pos]) {
      travelled += 6;
    } else {
      while (order[current_pos] != c) {
        travelled += 1;
        current_pos = (current_pos + 1) % 6;
      }
    }
  }

  // Part B

  std::map<char, long long int> occs;
  for (char c : instruction) {
    occs[c] += 1;
  }

  long long int travelled_b = 0;

  std::set<char> todo;
  for (const auto & [letter, occ] : occs) {
    if (occ > 1) {
      travelled_b += 6 * (occ - 1);
    }
    todo.emplace(letter);
  }

  struct FindNextLetterResult {
    size_t new_pos;
    int travelled;
  };

  const auto find_letter_pos = [&](char c) {
    for (size_t i = 0; i != std::strlen(order); ++i) {
      if (order[i] == c) {
        return i;
      }
    }
    
    return static_cast<size_t>(-1);
  };

  const auto find_next_letter = [&](std::set<char> & remaining, size_t pos) -> FindNextLetterResult {
    const size_t order_size = std::strlen(order);
    char best_letter = '0';
    FindNextLetterResult r;
    r.new_pos = 0;
    r.travelled = 0;

    for (const char candidate : remaining) {
      size_t position = find_letter_pos(candidate);
      size_t movement = (order_size + position - pos) % order_size;
      if (movement == 0) movement = order_size;

      if (movement > r.travelled) {
        best_letter = candidate;
        r.new_pos = position;
        r.travelled = movement;
      }
    }

    remaining.erase(best_letter);

    return r;
  };

  current_pos = 0;
  while (!todo.empty()) {
    const auto r = find_next_letter(todo, current_pos);
    travelled_b += r.travelled;
    current_pos = r.new_pos;
  }

  return Output(travelled, travelled_b);
}
