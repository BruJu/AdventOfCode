#include "../../common/advent_of_code.hpp"
#include <vector>
#include <algorithm>
#include <set>
#include <utility>

// https://adventofcode.com/2026/day/3

static
char get_symbol(const std::vector<std::string> & forest, size_t x, size_t y) {
  if (y >= forest.size()) return 'x';
  if (x >= forest[y].size()) return 'x';
  return forest[y][x];
}

static
bool is_a_square_of_trees(const std::vector<std::string> & forest, size_t x, size_t y, size_t size, size_t dy) {
  std::array<char, 4> trees{
    get_symbol(forest, x, y),
    get_symbol(forest, x + size - dy, y + dy), // top right
    get_symbol(forest, x - dy, y + size - dy), // bottom left
    get_symbol(forest, x + size - 2 * dy, y + size) // don't ask me to prove the 2*, I deduced it by drawing the rotation
  };
  
  // minus works because negative size_t are just big positives size_t
  return std::ranges::all_of(trees, [](char c) { return c == '#'; });
}


[[maybe_unused]]
static
Output day_2026_03_old(const std::vector<std::string> & lines, const DayExtraInfo &) {
  long long int squared = 0;

  for (size_t y = 0; y != lines.size(); ++y) {
    for (size_t x = 0; x != lines[y].size(); ++x) {
      if (lines[y][x] == '.') continue;
      
      for (size_t size = 1; x + size < lines[y].size() && y + size < lines.size(); ++size) {
        if (is_a_square_of_trees(lines, x, y, size, 0)) {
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
          if (is_a_square_of_trees(lines, x, y, size, dy)) {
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


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////

// I read that you would solve it by using the coordinates

Output day_2026_03(const std::vector<std::string> & lines, const DayExtraInfo &) {
  std::vector<std::pair<size_t, size_t>> points;

  for (size_t y = 0; y != lines.size(); ++y) {
    for (size_t x = 0; x != lines[y].size(); ++x) {
      if (lines[y][x] == '#') {
        points.emplace_back(std::pair(x, y));
      }
    }
  }

  constexpr auto is_tree = [](const std::vector<std::string> & grid, std::pair<size_t, size_t> point) {
    if (point.second >= grid.size()) return false;
    if (point.first >= grid[point.second].size()) return false;
    return grid[point.second][point.first] == '#';
  };

  long long int part_a = 0;
  long long int part_b = 0;

//  for (const auto & point_a : points) {
  for (auto it_a = points.begin(); it_a != points.end(); ++it_a) {
    const auto & point_a = *it_a;
//    for (const auto & point_b : points) {
//      if (point_a == point_b) continue;
    for (auto it_b = it_a + 1; it_b != points.end(); ++it_b) {
      const auto & point_b = *it_b;

      // point_a must be top left and point_b must be top right
      // By construction of the vector, points before point_a in the vector can never
      // pass these checks.
      if (point_a.first >= point_b.first) continue;
      if (point_a.second > point_b.second) continue;

      // Ok, compute dx and dy
      size_t dx = point_b.first - point_a.first;
      size_t dy = point_b.second - point_a.second;

      // Compute expected points. Don't worry about underflow, the grid is way smaller than the numbers that size_t can manipulate
      std::pair<size_t, size_t> bottom_left = point_a;
      bottom_left.first -= dy;
      bottom_left.second += dx;
      if (!is_tree(lines, bottom_left)) continue;

      std::pair<size_t, size_t> bottom_right = point_b;
      bottom_right.first -= dy;
      bottom_right.second += dx;
      if (!is_tree(lines, bottom_right)) continue;

      if (dy == 0) ++part_a;
      ++part_b;
    }
  }

  return Output(part_a, part_b);
}
