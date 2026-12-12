#include "../../common/advent_of_code.hpp"
#include <vector>
#include <ranges>
#include "../../util/interval.hpp"
#include "../../util/position.hpp"
#include <algorithm>
#include <optional>
#include <utility>
#include <compare>
#include <map>
#include <set>
#include <queue>

// https://adventofcode.com/2026/day/12


struct Position64 {
  std::int64_t x;
  std::int64_t y;

  [[nodiscard]] constexpr auto operator<=>(const Position64 &) const = default;


  [[nodiscard]] Position64 operator+(const Position64 & other) const {
    return Position64{ x + other.x, y + other.y };
  }

  [[nodiscard]] Position64 operator-(const Position64 & other) const {
    return Position64{ x - other.x, y - other.y };
  }

  [[nodiscard]] Position64 operator*(std::int64_t scalar) const {
    return Position64{ x * scalar, y * scalar };
  }

  [[nodiscard]] Position64 operator/(std::int64_t scalar) const {
    return Position64{ x / scalar, y / scalar };
  }
};


struct Room {
  char name;
  unsigned int level;

  [[nodiscard]] constexpr auto operator<=>(const Room &) const = default;
};

struct Access {
  struct Outcoming { std::int64_t steps; Position64 outcoming; };

  Position64 incoming;
  std::vector<Outcoming> out;
};


struct RoomSetup {
  std::vector<std::string> recursive;
  std::vector<std::string> mundane;
};


struct RoomDiscovery {
  std::map<char, RoomSetup> layout;

  unsigned int max_level;

  std::map<Room, std::vector<Access>> x;

  std::vector<Access> all;

  RoomDiscovery(std::map<char, RoomSetup> layout, unsigned int max_expansion) : layout(std::move(layout)), max_level(max_expansion) {
    all.emplace_back(Access{ Position64{ 0, 0 }, {} });

    all.back().out.emplace_back(Access::Outcoming{ 1, Position64{ -1,  0 } });
    all.back().out.emplace_back(Access::Outcoming{ 1, Position64{ +1,  0 } });
    all.back().out.emplace_back(Access::Outcoming{ 1, Position64{  0, -1 } });
    all.back().out.emplace_back(Access::Outcoming{ 1, Position64{  0, +1 } });
  }

  std::span<const Access> ensure_has_room(char name, unsigned int level) {
    if (name == '.') {
      return all;
    } else if (name == '#') {
      return {};
    }

    auto it = x.find(Room{ name, level });
    if (it != x.end()) return it->second;

    auto room_setup_it = layout.find(name);
    if (room_setup_it == layout.end()) throw std::runtime_error("????");

    if (level == max_level) {
      x[Room{ name, level }] = read_recursive(room_setup_it->second.mundane, level);
    } else {
      x[Room{ name, level }] = read_recursive(room_setup_it->second.recursive, level);
    }

    return x[Room{ name, level }];
  }

  std::vector<Access> read_recursive(std::span<const std::string> layout, unsigned int level) {
    std::vector<Access> out;

    const std::int64_t layout_size = static_cast<std::int64_t>(layout.size());

    std::int64_t size_of_this_room = 1;
    for (unsigned int i = level; i <= max_level; ++i) {
      size_of_this_room *= layout_size;
    }

    const std::int64_t sub_room_size = size_of_this_room / layout_size;


    const auto add_access = [&](std::vector<Access> & out, std::span<const std::string> layout, Position64 uncompressed_start_pos) {
      char sub_layout_name = layout[uncompressed_start_pos.y][uncompressed_start_pos.x];
      std::span<const Access> start = ensure_has_room(sub_layout_name, level + 1);

      
      Position64 pppp { uncompressed_start_pos.x * sub_room_size, uncompressed_start_pos.y * sub_room_size };


      for (const auto & [incoming, pairs] : start) {
        Position64 pppi = pppp + incoming;
        if (pppi.x != 0 && pppi.y != 0 && pppi.x + 1 != size_of_this_room && pppi.y + 1 != size_of_this_room) continue;

        std::map<Position64, std::int64_t> best_exit;

        std::map<Position64, std::int64_t> explored;
        explored.emplace(pppp + incoming, 0);

        std::priority_queue<
          std::pair<std::int64_t, Position64>,
          std::vector<std::pair<std::int64_t, Position64>>,
          std::greater<>
        > next_to_expl;

        const auto its_written_in_the_thunder = [&](Position64 p, std::int64_t steps) {
          const auto it = explored.find(p);
          if (it != explored.end() && it->second <= steps) return;

          explored[p] = steps;
          next_to_expl.emplace(steps, p);
        };

        for (const auto & p : pairs) {
          its_written_in_the_thunder(pppp + p.outcoming, p.steps);
        }

        while (!next_to_expl.empty()) {
          auto [steps, p] = next_to_expl.top();
          next_to_expl.pop();

          if (explored[p] > steps) {
            continue;
          }

          if (p.x < 0 || p.y < 0 || p.x == size_of_this_room || p.y == size_of_this_room) {
            const auto it_best_exit = best_exit.find(p);
            if (it_best_exit == best_exit.end() || it_best_exit->second > steps) {
              best_exit[p] = steps;
            }
            continue;
          }

          if (p.x > size_of_this_room || p.y > size_of_this_room) throw std::runtime_error("logical error, p.x or p.y > size");

          Position64 what_tile = p / sub_room_size;
          char u = layout[what_tile.y][what_tile.x];

          Position64 relative = p - (what_tile * sub_room_size);

          std::span<const Access> a = ensure_has_room(u, level + 1);

          for (const Access & a1 : a) {
            if (a1.incoming == relative) {
              for (const auto & p : a1.out) {
                its_written_in_the_thunder((what_tile * sub_room_size) + p.outcoming, steps + p.steps);
              }
            }
          }
        }

        if (best_exit.size() != 0) {
          auto & b = out.emplace_back(Access{ pppp + incoming, {} });
          for (const auto & [outcoming, steps] : best_exit) {
            b.out.emplace_back(steps, outcoming);
          }
        }
      }
    };


    for (std::int64_t i = 0; i != layout_size; ++i) {
      add_access(out, layout, Position64{ 0, i });
      add_access(out, layout, Position64{ layout_size - 1, i });
      if (i != 0) {
        add_access(out, layout, Position64{ i, 0 });
        add_access(out, layout, Position64{ i, layout_size - 1 });
      }
    }

    return out;
  }

  static std::vector<Access> read_access_mundane(std::span<const std::string> layout) {
    std::vector<Access> out;

    const auto add_access = [](std::vector<Access> & out, std::span<const std::string> layout, Position64 original_pos) {
      if (layout[original_pos.y][original_pos.x] != '.') return;

      const std::int64_t size = static_cast<std::int64_t>(layout.size());

      std::set<Position64> explored;
      explored.emplace(original_pos);

      std::queue<std::pair<Position64, std::int64_t>> next_to_expl;
      next_to_expl.emplace(original_pos, 0);

      while (!next_to_expl.empty()) {
        auto [p, steps] = next_to_expl.front();
        next_to_expl.pop();

        const auto consider = [&](std::int64_t x, std::int64_t y) {
          if (x < 0 || y < 0 || x >= size || y >= size) {
            if (steps == 0) return;

            out.emplace_back(Access{ original_pos, {} }).out.emplace_back(steps + 1, Position64{ x, y });
          } else {
            if (layout[y][x] != '.') return;
            Position64 pos { x ,y };
            if (explored.contains(pos)) return;
            explored.emplace(pos);
            next_to_expl.emplace(pos, steps + 1);
          }
        };

        consider(p.x - 1, p.y);
        consider(p.x + 1, p.y);
        consider(p.x, p.y - 1);
        consider(p.x, p.y + 1);
      }
    };

    const std::int64_t size = static_cast<std::int64_t>(layout.size());
    for (std::int64_t i = 0; i != size; ++i) {
      add_access(out, layout, Position64{ 0, i });
      add_access(out, layout, Position64{ i, 0 });
      add_access(out, layout, Position64{ size - 1, i });
      add_access(out, layout, Position64{ i, size - 1 });
    }

    return out;
  }

  



};



static
std::map<char, RoomSetup>
boring_input_processing(const std::vector<std::string> & lines) {
  std::map<char, RoomSetup> layout;

  auto it = lines.begin();
  while (it != lines.end()) {
    // Room "X":
    // 0123456

    char room_name = (*it)[6];

    RoomSetup setup;

    ++it;
    // empty line
    ++it;
    while (*it != "") {
      setup.recursive.emplace_back(*it);
      ++it;
      
    }
    ++it;
    while (it != lines.end() && *it != "") {
      setup.mundane.emplace_back(*it);
      ++it;
    }
    if (it != lines.end()) ++it;
    if (it != lines.end()) ++it;

    layout[room_name] = std::move(setup);
  }

  return layout;
}


Output day_2026_12(const std::vector<std::string> & lines, const DayExtraInfo & dei) {
  std::map<char, RoomSetup> layout = boring_input_processing(lines);
  unsigned int expansion_size = static_cast<unsigned int>(dei.part_a_extra_param);

  RoomDiscovery rd { layout, expansion_size };

  std::span<const Access> access = rd.ensure_has_room('T', 0);

  std::int64_t shortest = std::numeric_limits<std::int64_t>::max();
  std::int64_t max_x = 0;
  

  for (const Access & a : access) {
    if (a.incoming.x != 0) continue;
    for (const auto & [steps, outcoming] : a.out) {
      if (max_x < outcoming.x || (max_x == outcoming.x && shortest > steps)) {
        max_x = outcoming.x;
        shortest = steps;
      }
    }
  }

  return Output(shortest - 1, "cold");
}
 