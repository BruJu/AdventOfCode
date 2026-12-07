#include "../../common/advent_of_code.hpp"
#include <vector>
#include <variant>
#include <map>
#include <set>
#include <ranges>
#include <algorithm>
#include "../../util/instruction_reader.hpp"

// https://adventofcode.com/2026/day/7



// Part A
namespace {

struct ExactLocation {
  int x;
  int y;
};

struct RelativeLocation {
  std::string from;
  int dx;
  int dy;

  [[nodiscard]] bool operator==(const RelativeLocation & o) const {
    return std::tuple(from, dx, dy) == std::tuple(o.from, o.dx, o.dy);
  }
};

struct Between {
  std::string a;
  std::string b;
};

struct Point {
  std::string name;
  std::variant<ExactLocation, RelativeLocation, Between> where;
};

Point * find_by_name(std::span<Point> points, std::string_view name) {
  for (Point & point : points) {
    if (point.name == name) return &point;
  }

  return nullptr;
}


std::optional<ExactLocation> find(std::span<Point> points, std::string_view what) {
  Point * ptr_point = find_by_name(points, what);

  if (!ptr_point) return std::nullopt;

  if (ExactLocation * loc = std::get_if<ExactLocation>(&ptr_point->where)) {
    return *loc;
  } else if (RelativeLocation * relative = std::get_if<RelativeLocation>(&ptr_point->where)) {
    const auto opt_other = find(points, relative->from);
    if (!opt_other) return std::nullopt;

    ExactLocation exact_loc { opt_other->x + relative->dx, opt_other->y + relative->dy };
    ptr_point->where = exact_loc;
    return exact_loc;
  } else if (Between * between = std::get_if<Between>(&ptr_point->where)) {
    const auto opt_a = find(points, between->a);
    const auto opt_b = find(points, between->b);
    if (!opt_a || !opt_b) return std::nullopt;
    ExactLocation exact_loc { (opt_a->x + opt_b->x) / 2, (opt_a->y + opt_b->y) / 2 };
    ptr_point->where = exact_loc;
    return exact_loc;
  } else {
    return std::nullopt;
  }
}

}


// Part B
namespace {

struct OnSegment {
  std::string a;
  std::string b;
  int position; // 0 = left, 1 = middle, 2 = right

  [[nodiscard]] bool operator==(const OnSegment & aaaah) const {
    if (position == 1 && a == aaaah.b && b == aaaah.a) {
      return true;
    }

    return std::tuple(a, b, position) == std::tuple(aaaah.a, aaaah.b, aaaah.position);
  }
};

struct PointInfo {
  std::optional<ExactLocation> position;
  std::vector<RelativeLocation> relatives;
  std::vector<OnSegment> segments;
};


std::map<std::string, PointInfo> initialize_points_info(std::span<const Point> points) {
  std::map<std::string, PointInfo> infos;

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
      infos[point.name].segments.emplace_back(OnSegment{ between->a, between->b, 1 });
      infos[between->a].segments.emplace_back(OnSegment{ point.name, between->b, 0 });
      infos[between->b].segments.emplace_back(OnSegment{ between->a, point.name, 2 });
    }
  }

  struct SharedSegment {
    std::string name;
    OnSegment segment;
  };

  std::vector<SharedSegment> shared_segments;

  for (const auto & [name, info] : infos) {
    for (const auto & segment : info.segments) {
      shared_segments.emplace_back(SharedSegment{ name, segment });
    }
  }
  
  for (auto & [name, info] : infos) {
    for (const auto & segment : info.segments) {
      
      for (const auto & shared_segment : shared_segments) {
        if (segment == shared_segment.segment && name != shared_segment.name) {
          info.relatives.emplace_back(RelativeLocation{ shared_segment.name, 0, 0 });
        }
      }
    }
  }

  while (true) {
    bool stable = true;

    for (auto & [name, info] : infos) {
      for (auto & [other, info_other] : infos) {
        if (name == other) break;

        const auto it_same = std::find_if(
          info_other.relatives.begin(), 
          info_other.relatives.end(), 
          [&](const RelativeLocation & rel) {
            return rel.from == name;
          }
        );
        if (it_same != info_other.relatives.end()) break;


        for (const auto & relative : info.relatives) {
          const auto same_rel = std::ranges::find(info_other.relatives, relative);
          if (same_rel != info_other.relatives.end()) {
            info.relatives.emplace_back(RelativeLocation{ other, 0, 0 });
            info_other.relatives.emplace_back(RelativeLocation{ name, 0, 0 });

            stable = false;
            break;
          }
        }
      }
    }



    if (stable) break;
  }


  return infos;
}

bool grow(std::map<std::string, PointInfo> & map) {
  bool changed = false;

  for (auto & [name, info] : map) {
    if (info.position) continue;

    for (const auto & relative : info.relatives) {
      const auto loc_of_relative = map[relative.from].position;
      if (loc_of_relative) {
        info.position = loc_of_relative;
        info.position->x += relative.dx;
        info.position->y += relative.dy;
        changed = true;
        break; // ideally, it should not enter in the next loop
      }
    }

    for (const auto & segment : info.segments) {
      const auto loc_of_a = map[segment.a].position;
      const auto loc_of_b = map[segment.b].position;
      if (!loc_of_a || !loc_of_b) continue;

      int dx = loc_of_b->x - loc_of_a->x;
      int dy = loc_of_b->y - loc_of_a->y;

      if (segment.position == 0) {
        info.position = ExactLocation{ loc_of_a->x - dx, loc_of_a->y - dy };
      } else if (segment.position == 2) {
        info.position = ExactLocation{ loc_of_b->x + dx, loc_of_b->y + dy };
      } else {
        info.position = ExactLocation{ (loc_of_a->x + loc_of_b->x) / 2, (loc_of_a->y + loc_of_b->y) / 2 };
      }

      changed = true;
      break;
    }


  }

  return changed;
}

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

  const auto shovel_position = find(points, "SHOVEL");
  std::string shovel_postiion_str = std::format("{},{}", shovel_position ? shovel_position->x : -1, shovel_position ? shovel_position->y : -1);
  

  // Part B
  auto map = initialize_points_info(*opt_points);

  int nb_of_grow = 0;

  std::string x_position_str;
  while (true) {
    auto it = map.find("X");
    if (it == map.end()) {
      x_position_str = "No X";
      break;
    }

    if (it->second.position) {
      const auto x_position = it->second.position;
      x_position_str = std::format("{},{}", x_position->x, x_position->y);
      break;
    }

    if (!grow(map)) {
      x_position_str = std::format("stopped at {} growths", nb_of_grow);
      break;
    }
    nb_of_grow++;
  }

  
  return Output(shovel_postiion_str, x_position_str);
}



// A between B C
// D between A and C
// 