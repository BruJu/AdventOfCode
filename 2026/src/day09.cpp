#include "../../common/advent_of_code.hpp"
#include <vector>
#include <ranges>
#include "../../util/instruction_reader.hpp"
#include "../../util/position.hpp"
#include <iostream>


// https://adventofcode.com/2026/day/9





static
int get_cost(char c) {
  switch (c) {
    case '|': return 2;
    case '-': return 3;
    case 'F': return 5;
    case '7': return 7;
    case 'L': return 11;
    case 'J': return 13;
    default: return 0;
  }
}

void complete_grid(std::vector<std::string> & grid) {

  const auto trace = [](std::vector<std::string> & grid, char c, size_t x, size_t y, bj::Position diff) {
    bj::Position my_pos { static_cast<int>(x), static_cast<int>(y) };

    while (true) {
      my_pos += diff;

      if (my_pos.is_out_of_bound(grid)) return;
      if (grid[my_pos.y][my_pos.x] != '.') return;
      grid[my_pos.y][my_pos.x] = c;
    }
  };


  for (size_t y = 0; y != grid.size(); ++y) {
    for (size_t x = 0; x != grid[y].size(); ++x) {
      char c = grid[y][x];

      if (c == '|' || c == 'L' || c == 'J') trace(grid, '|', x, y, bj::Position{0, -1});
      if (c == '|' || c == '7' || c == 'F') trace(grid, '|', x, y, bj::Position{0, +1});
      if (c == '-' || c == '7' || c == 'J') trace(grid, '-', x, y, bj::Position{-1, 0});
      if (c == '-' || c == 'L' || c == 'F') trace(grid, '-', x, y, bj::Position{+1, 0});
    }
  }


}


char get(const std::vector<std::string> & grid, bj::Position p) {
  if (p.is_out_of_bound(grid)) return '#';
  return grid[p.y][p.x];
}

bool connected_from(char c, bj::Direction d) {
  if (c == '-') {
    return d == bj::Direction::Left || d == bj::Direction::Right;
  } else if (c == '|') {
    return d == bj::Direction::Top || d == bj::Direction::Down;
  } else if (c == 'F') {
    return d == bj::Direction::Right || d == bj::Direction::Down;
  } else if (c == '7') {
    return d == bj::Direction::Left || d == bj::Direction::Down;
  } else if (c == 'L') {
    return d == bj::Direction::Top || d == bj::Direction::Right;
  } else if (c == 'J') {
    return d == bj::Direction::Top || d == bj::Direction::Left;
  } else {
    return false;
  }

}


void corner_completion(std::vector<std::string> & grid) {
  while (true) {
    bool stable = true;

    for (size_t y = 0; y != grid.size(); ++y) {
      for (size_t x = 0; x != grid[y].size(); ++x) {
        if (grid[y][x] != '.') continue;
        bj::Position p = bj::Position::from(x, y);

        bad_static_vector<bj::Direction, 4> yes;
        bad_static_vector<bj::Direction, 4> no;

        
        for (bj::Direction d : { bj::Direction::Left, bj::Direction::Right, bj::Direction::Down, bj::Direction::Top }) {
          bj::Position pd = p;
          pd.move(d);
          
          char c = get(grid, pd);
          if (c == '#') {
            no.add(d);
          } else if (c == '.') {

          } else if (connected_from(c, bj::opposite(d))) {
            yes.add(d);
          } else {
            no.add(d);
          }
        }

        if (no.size() == 2) {
          yes = {};
          for (bj::Direction d : { bj::Direction::Left, bj::Direction::Right, bj::Direction::Down, bj::Direction::Top }) {
            if (std::ranges::find(no.get_all(), d) == no.get_all().end()) {
              yes.add(d);
            }
          }
        }

        if (yes.size() == 2) {
          for (char c : "F7JL-|") {
            if (connected_from(c, yes[0]) && connected_from(c, yes[1])) {
              grid[y][x] = c;
              stable = false;
              break;
            }
          }
        }





        



      }
    }







    if (stable) break;
  }
}


Output day_2026_09(const std::vector<std::string> & lines, const DayExtraInfo &) {

  std::vector<std::string> grid = lines;

  corner_completion(grid);

  // complete_grid(grid);

  long long int part_a = 0;
  for (size_t y = 0; y != grid.size(); ++y) {
    for (size_t x = 0; x != grid[y].size(); ++x) {
      int cost = get_cost(grid[y][x]);
      part_a += cost * ( 1  + static_cast<long long int>(x) * 1000 + static_cast<long long int>(y));
    }
  }

  for (const auto & line : grid) {
    std::cout << line << "\n";
  }

  
  

  return Output(
    part_a, 0
  );
}
