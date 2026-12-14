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

struct RoomSetup {
  std::vector<std::string> recursive;
  std::vector<std::string> mundane;
};

struct RoomDiscovery {
  static constexpr std::int64_t FROM_LEFT = -400;

  std::map<char, RoomSetup> layout;

  unsigned int max_level;

  std::map<
    std::tuple<char, unsigned int, Position64>,
    std::vector<std::pair<Position64, std::int64_t>>
  > cache;

  RoomDiscovery(std::map<char, RoomSetup> layout, unsigned int max_expansion)
  : layout(std::move(layout))
  , max_level(max_expansion) {
  }

  [[nodiscard]] std::optional<std::int64_t> find_shortest_from_left_to_right() {
    const std::int64_t layout_size = static_cast<std::int64_t>(layout['T'].mundane.size());

    std::int64_t big_size = layout_size;
    for (unsigned int i = 0; i != max_level; ++i) {
      big_size *= layout_size;
    }
    
    std::int64_t m = std::numeric_limits<std::int64_t>::max();

    const auto paths = get_paths_from('T', 0, Position64{ FROM_LEFT, 0 });

    for (const auto & [pos, length] : paths) {
      if (pos.x == big_size) {
        m = std::min(length, m);
      }
    }

    return m;
  }


  std::span<const std::pair<Position64, std::int64_t>> get_paths_from(
    char map,
    unsigned int level,
    Position64 pos
  ) {
    const auto key = std::tuple(map, level, pos);
    if (const auto it = cache.find(key); it != cache.end()) {
      return it->second;
    }

    auto r = compute_paths_from(map, level, pos);
    return cache.emplace(key, std::move(r)).first->second;
  }
  

private:

  struct RoomInfo {
    std::span<const std::string> layout;
    std::int64_t abstract_layout_size;
    std::int64_t room_size;
    std::int64_t tile_size;
  };

  [[nodiscard]] RoomInfo get_this_room_info(char map, unsigned int level) const {
      const auto setup = layout.find(map);
    if (setup == layout.end()) throw std::runtime_error("Unknown map");
    const auto & layout = level == max_level ? setup->second.mundane : setup->second.recursive;
    const std::int64_t abstract_layout_size = static_cast<std::int64_t>(layout.size());

    std::int64_t tile_size = 1;
    for (unsigned int i = level; i != max_level; ++i) tile_size *= abstract_layout_size;

    std::int64_t this_room_size = tile_size * abstract_layout_size;

    return RoomInfo {
      .layout = layout,
      .abstract_layout_size = abstract_layout_size,
      .room_size = this_room_size,
      .tile_size = tile_size
    };
  }

  char get_char_at(char map, unsigned int level, Position64 p) {
    if (level > max_level) return map;

    RoomInfo info = get_this_room_info(map, level);

    const Position64 tile = p / info.tile_size;
    const Position64 relative = p - (tile * info.tile_size);

    return get_char_at(info.layout[tile.y][tile.x], level + 1, relative);
  }

  [[nodiscard]]
  std::vector<std::pair<Position64, std::int64_t>> compute_paths_from(char map, unsigned int level, Position64 pos) {
    // ~~ . and # are hard coded to be passable and unpassable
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

    // ~~ Explore
    const RoomInfo room_info = get_this_room_info(map, level);

    // Output
    std::map<Position64, std::int64_t> shortest_to;

    struct GraphExploration {
      std::priority_queue<
        std::tuple<std::int64_t, Position64>,
        std::vector< std::tuple<std::int64_t, Position64> >,
        std::greater<>
      > queue;

      std::map<Position64, std::int64_t> dist_from_start;

      void add_outs(
        std::span<const std::pair<Position64, std::int64_t>> outs,
        Position64 offset, std::int64_t added_steps
      ) {
        for (const auto & [out_pos, out_steps] : outs) {
          const Position64 out_pos_big = out_pos + offset;
          const std::int64_t out_steps_big = out_steps + added_steps;

          const auto it = dist_from_start.find(out_pos_big);
          if (it == dist_from_start.end() || it->second > out_steps_big) {
            dist_from_start[out_pos_big] = out_steps_big;

            queue.emplace(out_steps_big, out_pos_big);
          }
        }
      }
    };

    GraphExploration graph_explore;

    // Initialize
    if (pos.x != FROM_LEFT) {
      graph_explore.dist_from_start.emplace(pos, 0);
      graph_explore.queue.emplace(0, pos);
    } else {
      for (std::int64_t ty = 0; ty != room_info.abstract_layout_size; ++ty) {
        const Position64 tile_top_left{ 0, ty * room_info.tile_size };

        const auto outs = get_paths_from(room_info.layout[ty][0], level + 1, Position64{ FROM_LEFT, 0 });
        graph_explore.add_outs(outs, tile_top_left, 0);

        // This is more efficient than emplacing all starting pos because
        // - Out paths from the left of the children are "compressed"
        // - Out paths are cached so when a (room name x level) is revisited, we already know the answer
      }
    }

    // Loop
    while (!graph_explore.queue.empty()) {
      const auto [steps, p] = graph_explore.queue.top();
      graph_explore.queue.pop();
      if (graph_explore.dist_from_start[p] < steps) continue;

      if (p.x < 0 || p.y < 0 || p.x >= room_info.room_size || p.y >= room_info.room_size) {
        shortest_to[p] = steps;
        continue;
      }

      const Position64 tile = p / room_info.tile_size;
      const Position64 tile_top_left = tile * room_info.tile_size;

      const auto outs = get_paths_from(room_info.layout[tile.y][tile.x], level + 1, p - tile_top_left);
      graph_explore.add_outs(outs, tile_top_left, steps);
    }
      
    // Compress the map into a vector
    std::vector<std::pair<Position64, std::int64_t>> r;

    for (const auto & [pos, steps] : shortest_to) {
      if (steps != 1) {
        r.emplace_back(pos, steps);
      }
    }

    return r;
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
  const std::int64_t path_length = rd.find_shortest_from_left_to_right().value_or(-1);
  return Output(path_length - 1, "cold");
}
