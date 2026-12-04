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

// https://adventofcode.com/2026/day/3

static
char get_symbol(const std::vector<std::string> & forest, size_t x, size_t y) {
  if (y >= forest.size()) return 'x';
  if (x >= forest[y].size()) return 'x';
  return forest[y][x];
}

static
bool is_square(const std::vector<std::string> & forest, size_t x, size_t y, size_t size) {
  std::array<char, 4> trees{
    get_symbol(forest, x, y),
    get_symbol(forest, x + size, y),
    get_symbol(forest, x, y + size),
    get_symbol(forest, x + size, y + size)
  };

  for (char c : trees) {
    if (c != '#') return false;
  }

  return true;
}

static
bool is_enixed(const std::vector<std::string> & forest, size_t x, size_t y, size_t size, size_t dy) {
  std::array<char, 4> trees{
    get_symbol(forest, x, y),
    get_symbol(forest, x + size - dy, y + dy), // top right
    get_symbol(forest, x - dy, y + size - dy), // bottom left
    get_symbol(forest, x + size - 2 * dy, y + size) // don't ask me to prove the 2*, I deduced it by drawing the rotation
  };
  
  // minus works because negative size_t are just big positives size_t

  for (char c : trees) {
    if (c != '#') return false;
  }

  return true;
}


Output day_2026_03(const std::vector<std::string> & lines, const DayExtraInfo &) {

  long long int squared = 0;

  for (size_t y = 0; y != lines.size(); ++y) {
    for (size_t x = 0; x != lines[y].size(); ++x) {
      if (lines[y][x] == '.') continue;
      
      for (size_t size = 1; x + size < lines[y].size() && y + size < lines.size(); ++size) {
        if (is_square(lines, x, y, size)) {
          ++squared;
        }
      }

    }
  }


  // Part B
  // We need to add a delta thingy to go down
  // dy varies from 0 included to size excluded
  
  long long int enixed = 0;

  for (size_t y = 0; y != lines.size(); ++y) {
    for (size_t x = 0; x != lines[y].size(); ++x) {
      if (lines[y][x] == '.') continue;
      
      for (size_t size = 1; size < lines.size(); ++size) {
        for (size_t dy = 0; dy != size; ++dy) {
          if (is_enixed(lines, x, y, size, dy)) {
            ++enixed;
          }
        }
      }

    }
  }

  return Output(squared, enixed);
}

/*
size=2
dy=1
.....
..#..
.#.#.
...#.
.....


*/