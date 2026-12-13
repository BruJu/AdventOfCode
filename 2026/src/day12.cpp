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


  std::map<
    std::tuple<char, unsigned int, Position64>,
    std::vector<std::pair<Position64, std::int64_t>>
  > cache;


  std::span<const std::pair<Position64, std::int64_t>> get(
    char map,
    unsigned int level,
    Position64 pos
  ) {
    const auto key = std::tuple(map, level, pos);
    if (const auto it = cache.find(key); it != cache.end()) {
      return it->second;
    }

    const auto compute = [&]() -> std::vector<std::pair<Position64, std::int64_t>> {
      if (map == '.') {
        std::vector<std::pair<Position64, std::int64_t>> r;
        r.emplace_back(Position64{ 0, -1 }, 1);
        r.emplace_back(Position64{ 0, +1 }, 1);
        r.emplace_back(Position64{ -1, 0 }, 1);
        r.emplace_back(Position64{ +1, 0 }, 1);
        return r;
      } else if (map == '#') {
        return {};
      }

      std::map<Position64, std::int64_t> x;

      // TODO
      const auto setup = layout.find(map);
      if (setup == layout.end()) throw std::runtime_error("Unknown map");
      const auto & layout = level == max_level ? setup->second.mundane : setup->second.recursive;
      const std::int64_t abstract_layout_size = static_cast<std::int64_t>(layout.size());

      std::int64_t tile_size = 1;
      for (unsigned int i = level; i != max_level; ++i) tile_size *= abstract_layout_size;

      std::int64_t this_room_size = tile_size * abstract_layout_size;

      std::priority_queue<
        std::tuple<std::int64_t, std::int64_t, Position64>,
        std::vector< std::tuple<std::int64_t, std::int64_t, Position64> >,
        std::greater<>
      > queue;
      std::map<Position64, std::int64_t> dist_from_start;


      if (pos.x != -400) { // Mega hack 1: -400 is the whole left side
        dist_from_start.emplace(pos, 0);
        queue.emplace(0, 0, pos);
      } else {
        for (std::int64_t ty = 0; ty != abstract_layout_size; ++ty) {
          const Position64 tile_top_left{ 0, ty * tile_size };

          const auto outs = get(layout[ty][0], level + 1, Position64{ -400, 0 });

          for (const auto & [out_pos, out_steps] : outs) {
            const Position64 p = out_pos + tile_top_left;

            const auto it = dist_from_start.find(p);
            if (it == dist_from_start.end() || it->second > out_steps) {
              dist_from_start[p] = out_steps;
              queue.emplace(out_steps + (level == 0 ? (this_room_size - p.x) : 0), out_steps, p);
            }
          }
        }
      }


      

      while (!queue.empty()) {
        const auto [prio, steps, p] = queue.top();
        queue.pop();
        if (dist_from_start[p] < steps) continue;

        if (p.x < 0 || p.y < 0 || p.x >= this_room_size || p.y >= this_room_size) {
          x[p] = steps;
          continue;
        }


        const Position64 tile = p / tile_size;
        const Position64 tile_top_left = tile * tile_size;

        const auto outs = get(layout[tile.y][tile.x], level + 1, p - tile_top_left);

        for (const auto & [out_pos, out_steps] : outs) {
          const Position64 out_pos_big = out_pos + tile_top_left;
          const std::int64_t out_steps_big = out_steps + steps;

          
          const auto it = dist_from_start.find(out_pos_big);
          if (it == dist_from_start.end() || it->second > out_steps_big) {
            dist_from_start[out_pos_big] = out_steps_big;

            queue.emplace(out_steps_big + (level == 0 ? (this_room_size - out_pos_big.x) : 0), out_steps_big, out_pos_big);
          }
        }
      }

      std::vector<std::pair<Position64, std::int64_t>> r;

      for (const auto & [pos, steps] : x) {
        if (steps == 1) continue;
        r.emplace_back(pos, steps);
      }

      return r;
    };

    auto r = compute();
    return cache.emplace(key, std::move(r)).first->second;
  }
  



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


  std::int64_t go_to_the_right() {
    const std::int64_t layout_size = static_cast<std::int64_t>(layout['T'].mundane.size());

    std::int64_t big_size = layout_size;
    for (unsigned int i = 0; i != max_level; ++i) {
      big_size *= layout_size;
    }

    //std::set<Position64> explored;
    std::priority_queue<
      std::tuple<std::int64_t, Position64, std::int64_t>,
      std::vector<std::tuple<std::int64_t, Position64, std::int64_t>>,
      std::greater<>
    > queue;

std::int64_t m = std::numeric_limits<std::int64_t>::max();

      const auto paths = get('T', 0, Position64{ -400, 0 });

      for (const auto & [pos, length] : paths) {
        if (pos.x != big_size) continue;

        m = std::min(length, m);


    }


    return m;

  }

  std::vector<std::pair<std::int64_t, Position64>> get_next(Position64 p, char map, unsigned int level) {
    if (level + 15 > max_level) {
      std::span<const Access> accesses = ensure_has_room(map, level);

      std::map<Position64, std::int64_t> bw;

      for (const auto & access : accesses) {
        if (access.incoming == p) {
          for (const auto & out1 : access.out) {
            const auto it = bw.find(out1.outcoming);
            if (it == bw.end() || out1.steps < it->second) {
              bw[out1.outcoming] = out1.steps;
            }
          }
        }
      }

      std::vector<std::pair<std::int64_t, Position64>> out;
      for (const auto & [pos, s] : bw) {
        out.emplace_back(s, pos);
      }
      return out;
    } else {


    const auto it = layout.find(map);
    if (it == layout.end()) throw std::runtime_error("unknown room");

    std::span<const std::string> l = level == max_level ? it->second.mundane : it->second.recursive;

    std::int64_t s = static_cast<std::int64_t>(l.size());

    std::int64_t big_room = s;
    for (unsigned int i = level; i < max_level; ++i) big_room *= s;
    big_room /= s;

    Position64 on_layout = p / big_room;
    Position64 oui = p - on_layout * big_room;


      std::vector<std::pair<std::int64_t, Position64>> out = get_next(oui, l[on_layout.y][on_layout.x], level + 1);

      for (auto & [a, b] : out) {
        b = on_layout * big_room + b;
      }

      return out;
    }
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
  const std::int64_t path_length = rd.go_to_the_right();
  return Output(path_length - 1, "cold");
}
 