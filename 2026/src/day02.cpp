#include "../../common/advent_of_code.hpp"
#include <vector>
#include <set>

// https://adventofcode.com/2026/day/2

static
long long int day_2026_02_part_a(const std::string_view order, const std::string_view instruction) {
  size_t current_pos = 0;
  long long int travelled = 0;

  for (char c : instruction) {
    if (c == order[current_pos]) {
      travelled += order.size();
    } else {
      while (order[current_pos] != c) {
        travelled += 1;
        current_pos = (current_pos + 1) % order.size();
      }
    }
  }

  return travelled;
}

static
long long int day_2026_02_part_b(const std::string_view order, const std::string_view instruction) {
  long long int travelled = 0;

  // For each character, node that we need to go to it.
  // If we already know we have to go to it, consider that after reaching it the first time,
  // we will go to it again and earn the maximum possible length.
  std::set<char> char_needed;
  for (char c : instruction) {
    if (c == order[0] || char_needed.contains(c)) {
      travelled += order.size();
    } else {
      char_needed.emplace(c);
    }
  }

  // Utiltiy function to find the farthest letter in order
  struct FindNextLetterResult {
    char best_letter = '0';
    size_t new_pos = 0;
    int travelled = 0;
  };

  const auto find_next_letter = [](std::string_view order, std::set<char> & remaining, size_t pos) -> FindNextLetterResult {
    FindNextLetterResult r;

    for (const char candidate : remaining) {
      size_t position = order.find(candidate);
      size_t movement = (order.size() + position - pos) % order.size();
      if (movement == 0) movement = order.size(); // should not happen as we caught it earlier

      if (static_cast<int>(movement) > r.travelled) {
        r.best_letter = candidate;
        r.new_pos = position;
        r.travelled = movement;
      }
    }

    remaining.erase(r.best_letter);

    return r;
  };

  // Empty the set
  size_t current_pos = 0;
  while (!char_needed.empty()) {
    const auto r = find_next_letter(order, char_needed, current_pos);
    
    
    travelled += r.travelled;
    current_pos = r.new_pos;
  }
  
  // Done
  return travelled;
}


Output day_2026_02(const std::vector<std::string> & lines, const DayExtraInfo &) {
  const std::string_view order = "roygbv";
  const std::string & instruction = lines[0];

  return Output(
    day_2026_02_part_a(order, instruction),
    day_2026_02_part_b(order, instruction)
  );
}
