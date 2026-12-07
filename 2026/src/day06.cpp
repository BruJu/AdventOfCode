#include "../../common/advent_of_code.hpp"
#include <vector>
#include <variant>
#include <map>
#include <set>
#include <ranges>
#include <algorithm>

// https://adventofcode.com/2026/day/6

using Int = long long int;


static
void remove_nodes(
  std::map<int, std::set<int>> & connections,
  const std::set<int> & nodes_to_remove
) {
  for (const auto removed_1 : nodes_to_remove) {
    connections.erase(removed_1);
  }

  // Remove them from the list of connections of remaining lights
  for (auto & [_, links] : connections) {
    auto it = links.begin();
    while (it != links.end()) {
      if (nodes_to_remove.contains(*it)) {
        it = links.erase(it);
      } else {
        ++it;
      }
    }
  }
}

static
int find_mid(std::map<int, std::set<int>> connections) {
  constexpr auto remove = [](std::map<int, std::set<int>> & connections) {
    std::set<int> removed;

    // Find lights that are on the border
    for (const auto & [id, links] : connections) {
      if (links.size() != 4) {
        removed.emplace(id);
      }
    }

    // Remove them
    remove_nodes(connections, removed);
  };

  while (connections.size() > 1) {
    remove(connections);
  }

  return connections.begin()->first;
}



Output day_2026_06(const std::vector<std::string> & lines, const DayExtraInfo & dei) {
  std::map<int, std::set<int>> connections;


  for (const auto & line : lines) {
    const auto vals = bj::extract_ints_from_line(line);

    for (size_t i = 1; i != vals.size(); ++i) {
      connections[vals[0]].emplace(vals[i]);
      connections[vals[i]].emplace(vals[0]);
    }
  }

  const int mid = find_mid(connections);

  // Part B
  // 1- find a corner (it's easy). This is now 0,0
  // 2- one of its neighbour is 1,0, the other is 0,1. continue drawing the border
  // 2bis- when the border is done, assign 1,1 (it's the shared neighbour of 1,0 and 0,1), remove the border, go back to 2
  // 3- locate id 1, id 2 and id 3
  // 4- from the difference of coordinates between 1 and 2, rotate / mirror the grid until ok
  // 5- apply an offset such that 1 is now ok
  // 6- check if 2 and 3 are also in correct position (if not, panic)
  // 7- find 2026


  
  return Output(mid, 0);
}
