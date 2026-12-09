#include "../../common/advent_of_code.hpp"
#include <vector>
#include <variant>
#include <map>
#include <set>
#include <ranges>
#include <algorithm>
#include "../../util/instruction_reader.hpp"
#include <iostream>
#include <compare>


// https://adventofcode.com/2026/day/7

namespace {

struct ExactLocation {
  int x;
  int y;

  constexpr auto operator<=>(const ExactLocation &) const = default;
};

struct RelativeLocation {
  std::string from;
  int dx;
  int dy;

  constexpr auto operator<=>(const RelativeLocation &) const = default;
};

struct Between {
  std::string a;
  std::string b;

  constexpr auto operator<=>(const Between &) const = default;
};

struct Point {
  std::string name;
  std::variant<ExactLocation, RelativeLocation, Between> where;
};

struct OnEdge {
  std::string edge;
  std::string middle;

  constexpr auto operator<=>(const OnEdge &) const = default;
};


template<typename Key>
struct DuplicateFinder {
  std::map<Key, std::string> map;

  std::optional<std::string> add(std::string name, Key key) {
    auto it = map.find(key);
    if (it == map.end() || it->second == name) {
      map[key] = name;
      return std::nullopt;
    } else {
      return it->second;
    }
  }
};

struct TheMap {
  struct PointInfo {
    std::optional<ExactLocation> position;
    std::vector<RelativeLocation> relatives;
    std::vector<Between> between;
    std::vector<OnEdge> edges;
  };

  std::map<std::string, PointInfo, std::less<>> infos;
  std::map<std::string, std::string, std::less<>> synonyms;
  
  unsigned int total_grow_calls = 0;


  explicit TheMap(std::span<const Point> points) {
    for (const Point & point : points) {
      if (const ExactLocation * loc = std::get_if<ExactLocation>(&point.where)) {
        infos[point.name].position = *loc;
      } else if (const RelativeLocation * relative = std::get_if<RelativeLocation>(&point.where)) {
        infos[point.name].relatives.emplace_back(*relative);

        RelativeLocation invert;
        invert.from = point.name;
        invert.dx = -relative->dx;
        invert.dy = -relative->dy;
        infos[relative->from].relatives.emplace_back(invert);
      } else if (const Between * between = std::get_if<Between>(&point.where)) {
        infos[point.name].between.emplace_back(*between);
        infos[between->a].edges.emplace_back(OnEdge{ between->b, point.name });
        infos[between->b].edges.emplace_back(OnEdge{ between->a, point.name });
      }
    }

    add_new_synonyms();
  }


  std::string find_location_of(std::string_view point) {
    while (true) {
      // Inside the loop bevause grow may rename point
      const auto true_name_it = synonyms.find(point);
      const std::string true_name = true_name_it == synonyms.end() ? std::string(point) : true_name_it->second;

      auto point_info_it = infos.find(true_name);
      if (point_info_it == infos.end()) return std::string(point) + " does not exist";

      if (point_info_it->second.position) {
        return std::format("{},{}", point_info_it->second.position->x, point_info_it->second.position->y);
      }

      if (!grow()) {
        return std::format("Can no longer grow after {}, this is a Z3 day", total_grow_calls);
      }
    }
  }

private:

  /// Deduce the exact location of points from others.
  /// This function may add new synonyms, which would invalidate existing iterators and stuff
  bool grow() {
    bool changed = false;

    for (auto & [name, info] : infos) {
      if (info.position) continue;

      // Point is relative to a known point
      for (const auto & relative : info.relatives) {
        const auto loc_of_relative = infos[relative.from].position;
        if (loc_of_relative) {
          info.position = loc_of_relative;
          info.position->x += relative.dx;
          info.position->y += relative.dy;
          changed = true;
          break;
        }
      }
      if (info.position) continue;

      // Point is between two known point
      for (const auto & segment : info.between) {
        const auto loc_of_a = infos[segment.a].position;
        const auto loc_of_b = infos[segment.b].position;
        if (!loc_of_a || !loc_of_b) continue;

        info.position = ExactLocation{ (loc_of_a->x + loc_of_b->x) / 2, (loc_of_a->y + loc_of_b->y) / 2 };
        changed = true;
        break;
      }
      if (info.position) continue;


      // Point is on the edge of a segment in which the two other points are known
      for (const auto & edge : info.edges) {
        const auto loc_of_a = infos[edge.edge].position;
        const auto loc_of_b = infos[edge.middle].position;
        if (!loc_of_a || !loc_of_b) continue;

        int dx = loc_of_b->x - loc_of_a->x;
        int dy = loc_of_b->y - loc_of_a->y;

        info.position = ExactLocation{ loc_of_b->x + dx, loc_of_b->y + dy };
        changed = true;
        break;
      }
      if (info.position) continue;
    }

    // If two points are at the same place, they are the same points
    DuplicateFinder<ExactLocation> known_coordinates;
    for (const auto & [name, info] : infos) {
      if (!info.position) continue;
      const auto dupe = known_coordinates.add(name, *info.position);
      if (dupe) {
        add_synonym(name, *dupe);
        add_new_synonyms();
        ++total_grow_calls;
        return true;
      }
    }

    // End of grow
    if (changed) {
      ++total_grow_calls;
    }

    return changed;
  }

  /// Add the fact that a and b are the same point. Merges the def of b into a, and add b as a synonym of a
  void add_synonym(std::string a, std::string b) {
    if (a == b) throw std::runtime_error("add_synonym(): a == b");
    if (infos.find(a) == infos.end()) throw std::runtime_error("add_synonym(): a unknown");
    if (infos.find(b) == infos.end()) throw std::runtime_error("add_synonym(): b unknown");

    // New synonym
    for (auto & [existing, renaming] : synonyms) {
      if (renaming == b) {
        renaming = a;
      }
    }
    synonyms.emplace(b, a);

    // Merge b and a definitions
    auto & a_def = infos.find(a)->second;
    auto b_def_it = infos.find(b);
    const auto & b_def = infos.find(b)->second;

    if (b_def.position) {
      a_def.position = b_def.position;
    }

    for (const auto & relative : b_def.relatives) {
      a_def.relatives.emplace_back(relative);
    }

    for (const auto & segments : b_def.between) {
      a_def.between.emplace_back(segments);
    }

    for (const auto & segments : b_def.edges) {
      a_def.edges.emplace_back(segments);
    }

    infos.erase(b_def_it);

    // Remove all ocurrences of b

    const auto replace_occ = [&](std::string & str) { if (str == b) str = a; };

    for (auto & [_, info] : infos) {
      for (auto & rel : info.relatives) {
        replace_occ(rel.from);
      }

      for (auto & edge : info.edges) {
        replace_occ(edge.edge);
        replace_occ(edge.middle);
      }

      for (auto & between : info.between) {
        replace_occ(between.a);
        replace_occ(between.b);
      }
    }
  }


  /// Try deducing new synonyms from existing info. This function is recursive and invalidate existing iterators
  /// if new synonyms are found.
  void add_new_synonyms() {
    const auto restart = [&](std::string name, std::optional<std::string> dupe) {
      add_synonym(name, *dupe);
      add_new_synonyms();
    };

    for (auto & [name, info] : infos) {
      // Remove relative to itself
      // If a point is relative to a point at the same position, add synonym
      {
        auto it = info.relatives.begin();
        while (it != info.relatives.end()) {
          if (it->from == name) {
            it = info.relatives.erase(it);
          } else if (it->dx == 0 && it->dy == 0) {
            add_synonym(name, it->from);
            return add_new_synonyms();
          } else {
            ++it;
          }
        }
      }

      // Clean between and edges

      {
        auto it = info.between.begin();
        while (it != info.between.end()) {
          if (it->a == name) {
            if (it->b == name) {
              it = info.between.erase(it);
            } else {
              return restart(it->b, name);
            }
          } else {
            if (it->b == name) {
              return restart(it->a, name);
            } else {
              ++it;
            }
          }
        }
      }
      {
        auto it = info.edges.begin();
        while (it != info.edges.end()) {
          if (it->edge == name) {
            if (it->middle == name) {
              it = info.edges.erase(it);
            } else {
              return restart(it->middle, name);
            }
          } else {
            if (it->middle == name) {
              return restart(it->edge, name);
            } else {
              ++it;
            }
          }
        }
      }
    }

    // Find points that share the same relative

    {
      DuplicateFinder<RelativeLocation> all_relatives;

      for (auto & [name, info] : infos) {
        for (const auto & rel : info.relatives) {
          if (const auto dupe = all_relatives.add(name, rel)) {
            return restart(name, dupe);
          }
        }
      }
    }

    // Same Edge
    {
      DuplicateFinder<OnEdge> all_edges;
      DuplicateFinder<std::pair<std::string, std::string>> all_between;

      for (auto & [name, info] : infos) {
        for (auto & edge : info.edges) {
          if (const auto dupe = all_edges.add(name, edge)) {
            return restart(name, dupe);
          }
        }
        for (auto & between : info.between) {
          auto key = between.a < between.b ? std::pair(between.a, between.b) : std::pair(between.b, between.a);
          if (const auto dupe = all_between.add(name, key)) {
            return restart(name, dupe);
          }
        }
      }
    }
  }
};



}


Output day_2026_07(const std::vector<std::string> & lines, const DayExtraInfo & dei) {
  bj::InstructionReader<Point> converter;

  converter.add_handler(
    R"(([A-Z]+) is at ([0-9]+),([0-9]+))",
    [](const std::vector<std::string> & values) -> Point {
      return Point { values[0], ExactLocation{ std::stoi(values[1]), std::stoi(values[2]) }};
    }
  );

  converter.add_handler(
    R"(([A-Z]+) is (-?\+?[0-9]+),(-?\+?[0-9]+) from ([A-Z]+))",
    [](const std::vector<std::string> & values) -> Point {
      return Point { values[0], RelativeLocation{ values[3], std::stoi(values[1]), std::stoi(values[2]) }};
    }
  );

  converter.add_handler(
    R"(([A-Z]+) is between ([A-Z]+) and ([A-Z]+))",
    [](const std::vector<std::string> & values) -> Point {
      return Point { values[0], Between{ values[1], values[2] }};
    }
  );

  const auto opt_points = converter(lines);

  if (!opt_points) return Output("bad parsing", ":(");

  std::vector<Point> points = *opt_points;

  TheMap map{ points };
  
  return Output(
    map.find_location_of("SHOVEL"),
    map.find_location_of("X")
  );
}
