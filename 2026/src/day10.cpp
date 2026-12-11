#include "../../common/advent_of_code.hpp"
#include <vector>
#include <ranges>
#include "../../util/instruction_reader.hpp"
#include "../../util/position.hpp"
#include <iostream>
#include <queue>
#include <set>
#include <algorithm>
#include <ranges>
#include <unordered_map>


namespace {

static
std::vector<std::vector<std::string>> group_cut(const std::vector<std::string> & lines) {
  std::vector<std::vector<std::string>> out;

  for (const std::string & s : lines) {
    if (s == "") {
      out.emplace_back();
    } else {
      if (out.empty()) out.emplace_back();
      out.back().emplace_back(s);
    }
  }  

  return out;
}


}


// https://adventofcode.com/2026/day/10

static
std::vector<bj::Position> find_all_pos_of(std::span<const std::string> grid, char c) {
  std::vector<bj::Position> res;

  for (size_t y = 0; y != grid.size(); ++y) {
    for (size_t x = 0; x != grid[0].size(); ++x) {
      if (grid[y][x] == c) {
        res.emplace_back(bj::Position::from(x, y));
      }
    }
  }

  return res;
}

static
std::vector<std::vector<long long int>> make_distance_to_shelter(std::span<const std::string> grid, char shelter) {
  // we assume that # are walls
  // and that there are walls around all the positions
  // and only one shelter is reachable per region

  std::vector<std::vector<long long int>> out;
  for (const auto & line : grid) {
    out.emplace_back().resize(line.size(), -1);
  }

  std::queue<std::pair<bj::Position, long long int>> to_explore;

  for (const auto pos : find_all_pos_of(grid, shelter)) {
    to_explore.emplace(pos, 0);
    out[pos.y][pos.x] = 0;
  }

  while (!to_explore.empty()) {
    const auto [pos, distance] = to_explore.front();
    to_explore.pop();

    pos.for_each_neighbour([&](bj::Position n) {
      if (out[n.y][n.x] != -1) return;
      if (grid[n.y][n.x] == '#') return;

      out[n.y][n.x] = distance + 1;
      to_explore.emplace(n, distance + 1);
    });
  }

  return out;
}

static
long long int solve_part_a(std::span<const std::string> grid) {
  const auto distance_to_shelter = make_distance_to_shelter(grid, 'S');

  long long int sum_of_shortest_path = 0;

  for (size_t y = 0; y != grid.size(); ++y) {
    for (size_t x = 0; x != grid[0].size(); ++x) {
      if (grid[y][x] == '@') {
        sum_of_shortest_path += distance_to_shelter[y][x];
      }
    }
  }

  return sum_of_shortest_path;
}

constexpr auto FOUR_DIRECTIONS = { bj::Direction::Left, bj::Direction::Right, bj::Direction::Down, bj::Direction::Top };

static
long long int solve_part_b(std::span<const std::string> grid) {
  const auto dist_to_shelter = make_distance_to_shelter(grid, 'S');
  std::vector<bj::Position> robots = find_all_pos_of(grid, '@');

  const auto for_priority = [&](std::vector<bj::Position> robots, long long int current_cost) {
    long long int min_dist_cheating = 0;
    for (const auto robot : robots) {
      min_dist_cheating = std::max(dist_to_shelter[robot.y][robot.x], min_dist_cheating);
    }
    return std::tuple(current_cost + min_dist_cheating, current_cost, robots);
  };

  std::map<std::vector<bj::Position>, long long int> robots_to_minimal_found_cost;
  using State = std::tuple<long long int, long long int, std::vector<bj::Position>>;
  std::priority_queue<State, std::vector<State>, std::greater<>> queue;
  robots_to_minimal_found_cost[robots] = 0;
  queue.emplace(for_priority(robots, 0));

  
  while (!queue.empty()) {
    const auto [_, current_cost, robots] = queue.top();
    queue.pop();


    if (std::ranges::all_of(robots, [&](bj::Position x) { return grid[x.y][x.x] == 'S'; })) {
      return current_cost;
    }


    for (bj::Direction dir : FOUR_DIRECTIONS) {
      std::vector<bj::Position> robots_copy = robots;

      for (bj::Position & pos : robots_copy) {
        pos.move(dir);
        if (grid[pos.y][pos.x] == '#') { // oops
          pos.move(bj::opposite(dir));
        }
      }

      auto it = robots_to_minimal_found_cost.find(robots_copy);
      if (it == robots_to_minimal_found_cost.end() || it->second > current_cost + 1) {
        robots_to_minimal_found_cost[robots_copy] = current_cost + 1;
        queue.emplace(for_priority(robots_copy, current_cost + 1));
      }
    }
  }

  return -1;
}

Output day_2026_10(const std::vector<std::string> & lines, const DayExtraInfo &) {
  std::vector<std::vector<std::string>> regions = group_cut(lines);

  long long int part_a = 1;
  long long int part_b = 1;

  for (const std::vector<std::string> & region : regions) {
    part_a *= solve_part_a(region);
    part_b *= solve_part_b(region);
  }

  return Output(part_a, part_b);
}
