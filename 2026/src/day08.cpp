#include "../../common/advent_of_code.hpp"
#include <vector>
#include <ranges>
#include "../../util/instruction_reader.hpp"
#include <iostream>


// https://adventofcode.com/2026/day/8


static
char find_char(std::string_view str, size_t pos) {
  if (pos <= str.size()) return str[pos - 1];

  size_t virtual_size = str.size();
  size_t step = 1;

  while (virtual_size + step < pos) {
    virtual_size += step;
    ++step;
  }

  const size_t overflow = pos - virtual_size;
  return find_char(str, step + (step - overflow));
}




Output day_2026_08(const std::vector<std::string> & lines, const DayExtraInfo &) {
  constexpr auto give_me_the_thing = [](std::string line) {
    return line.substr(line.find(':') + 2);
  };

  const std::string seed = give_me_the_thing(lines[0]);
  const size_t start = std::stoul(give_me_the_thing(lines[1]));
  const size_t length = std::stoul(give_me_the_thing(lines[2]));


  // Part A
  int step = 1;

  std::string full_seed = seed;

  while (full_seed.size() < start + length) {
    std::string v = full_seed.substr(step - 1, step);
    for (char c : v | std::views::reverse) {
      full_seed += c;
    }

    ++step;
  }

  std::string part_a = full_seed.substr(start - 1, length);

  // Part B
  constexpr size_t offset = 100000000000000ull;

  std::string part_b;
  for (size_t i = 0; i != length; ++i) {
    part_b += find_char(seed, start + offset + i);
  }

  return Output(
    part_a, part_b
  );
}
