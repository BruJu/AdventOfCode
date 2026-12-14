#include "../../common/advent_of_code.hpp"
#include "../../util/position.hpp"
#include <vector>
#include <variant>
#include <map>
#include <set>
#include <ranges>
#include <algorithm>
#include <queue>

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


static
std::string do_part_b(
  std::map<int, std::set<int>> connections,
  bj::Position expected_pos_of_1,
  bj::Position expected_pos_of_2,
  bj::Position expected_pos_of_3,
  int who_we_want
) {
  struct CoordToId {
    std::map<int, std::set<int>> connections;
    std::map<int, bj::Position> id_to_coord;

    std::optional<int> find_with_unknown_neighbours(int unknown_neighbours) {
      for (const auto & [id, neighbours] : connections) {
        int unknown = 0;
        for (const int neighbour : neighbours) {
          if (id_to_coord.find(neighbour) == id_to_coord.end()) {
            ++unknown;
          }
        }

        if (unknown == unknown_neighbours) {
          return id;
        }
      }

      return std::nullopt;
    }

    [[nodiscard]] const std::set<int> & get_neighbours(int id) const {
      const auto it = connections.find(id);
      if (it == connections.end()) throw std::runtime_error("No neighbours for a point " + std::to_string(id));
      return it->second;
    }

    void assign(int id, bj::Position pos) {
      id_to_coord[id] = pos;
    }

    void assign_border(int id, bj::Position vect) {
      bj::Position pos = vect;
      assign(id, pos);

      const auto find_next = [&](int me) -> std::optional<int> {
        const auto & neighbours = get_neighbours(me);
        if (neighbours.size() == 2) return std::nullopt;

        std::optional<std::pair<int, size_t>> a;

        for (const int neighbour : get_neighbours(me)) {
          if (id_to_coord.contains(neighbour)) continue;

          size_t nn_size = get_neighbours(neighbour).size();

          if (!a || a->second > nn_size) {
            a = std::pair(neighbour, nn_size);
          }
        }

        return a.transform([](std::pair<int, size_t> x) { return x.first; });
      };

      while (const auto next = find_next(id)) {
        pos += vect;
        assign(*next, pos);
        id = *next;
      }
    }
    
    void finish_the_square(int ignition) {
      // we want to explore all neighbours of ignition such that:
      // They have 2 known neighbours
      // They are unknown

      std::queue<int> flames;
      flames.emplace(ignition);

      while (!flames.empty()) {
        const int flame = flames.front();
        flames.pop();

        for (const int neighbour : get_neighbours(flame)) {
          if (id_to_coord.contains(neighbour)) continue;

          bad_static_vector<bj::Position, 4> pos;
          for (const int nn : get_neighbours(neighbour)) {
            const auto it_pos = id_to_coord.find(nn);
            if (it_pos == id_to_coord.end()) continue;
            pos.add(it_pos->second);
          }

          if (pos.size() == 2) {
            bj::Position new_pos( std::max(pos[0].x, pos[1].x), std::max(pos[0].y, pos[1].y) );
            assign(neighbour, new_pos);

            flames.emplace(neighbour);
          }
        }
      }
    }

    [[nodiscard]] bj::Position get_pos_of(int id) const {
      const auto it = id_to_coord.find(id);
      if (it == id_to_coord.end()) throw std::runtime_error("Unknown location for a point " + std::to_string(id));
      return it->second;
    }

    void rotate() {
      for (auto & [_, coor] : id_to_coord) {
        std::swap(coor.x, coor.y);
        coor.x *= -1;
      }
    }
    void mirror(bj::Position multiplicator) {
      for (auto & [_, coor] : id_to_coord) {
        coor.x *= multiplicator.x;
        coor.y *= multiplicator.y;
      }
    }

    void translate(bj::Position vect) {
      for (auto & [_, coor] : id_to_coord) {
        coor.x += vect.x;
        coor.y += vect.y;
      }
    }
  };


  CoordToId map{ connections, {} };

  // This may not work for a map of size < 3 * 3

  // 1- find a corner (it's easy). This is now 0,0
  const auto opt_corner = map.find_with_unknown_neighbours(2);
  if (opt_corner == std::nullopt) return "No corner";

  const int corner_id = *opt_corner;

  map.assign(corner_id, bj::Position{0, 0});

  // 2- one of its neighbour is 1,0, the other is 0,1. Draw border
  const auto & corner_neighbours = map.get_neighbours(corner_id);
  const int right_of_corner = *corner_neighbours.begin();
  const int bottom_of_corner = *(++corner_neighbours.begin());

  map.assign_border(right_of_corner, bj::Position{1, 0});
  map.assign_border(bottom_of_corner, bj::Position{0, 1});

  // 3- when the border is done, assign 1,1
  map.finish_the_square(right_of_corner);

  // 3- locate id 1, id 2 and id 3
  // 4- from the difference of coordinates between 1 and 2, rotate / mirror the grid until ok

  // Another approach would be to set the positions of 1 2 and 3, and give possibile coordinates for all other points
  // between 1 2 and 3. And the three paths would probably only give one possible result.

  // List of operations: 
  // - Rotate 0, Rotate 90, Rotate 180, Rotate 270
  // - Do not touch, mirror horizontaly 
  // - Do not touch, mirror vertically (maybe redundant?)
  int loop_id = 0;
  int loop_total = 4 * 2 * 2;


  const auto expected_d12 = expected_pos_of_1 - expected_pos_of_2;
  const auto expected_d13 = expected_pos_of_1 - expected_pos_of_3;
  const auto expected_d23 = expected_pos_of_2 - expected_pos_of_3;

  while (loop_id != loop_total) {
    const auto current_d12 = map.get_pos_of(1) - map.get_pos_of(2);
    const auto current_d13 = map.get_pos_of(1) - map.get_pos_of(3);
    const auto current_d23 = map.get_pos_of(2) - map.get_pos_of(3);

    if (expected_d12 == current_d12 && expected_d13 == current_d13 && expected_d23 == current_d23) break;

    map.rotate();

    ++loop_id;
    if (loop_id % 4 == 0) map.mirror(bj::Position{ -1, 1 });
    if (loop_id % 8 == 0) map.mirror(bj::Position{ 1, -1 });
  }

  if (loop_id == loop_total) {
    throw std::runtime_error("could not align all the dx/dy of pos 1 2 3");
  }

  
  // 5- apply an offset such that 1 is now ok
  map.translate(map.get_pos_of(1) * -1);
  map.translate(expected_pos_of_1);

  // 6- check if 2 and 3 are also in correct position (if not, panic)
  if (map.get_pos_of(2) != expected_pos_of_2) {
    throw std::runtime_error("Bad pos of 2 after translation");
  }
  if (map.get_pos_of(3) != expected_pos_of_3) {
    throw std::runtime_error("Bad pos of 2 after translation (is it really a translation or am i translating bad french to english?)");
  }

  // 7- find 2026
  bj::Position pos = map.get_pos_of(who_we_want);
  return std::format("{},{}", pos.x, pos.y);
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

  bj::Position pos_of_1 = dei.part_b_extra_param == 7 ? bj::Position{ 11, 20 } : bj::Position{ 47, 30 };
  bj::Position pos_of_2 = dei.part_b_extra_param == 7 ? bj::Position{ 10, 22 } : bj::Position{ 29, 59 };
  bj::Position pos_of_3 = dei.part_b_extra_param == 7 ? bj::Position{ 12, 20 } : bj::Position{ 56, 35 };
  int we_want = dei.part_b_extra_param;

  const auto part_b = do_part_b(connections, pos_of_1, pos_of_2, pos_of_3, we_want);

  return Output(mid, part_b);
}
