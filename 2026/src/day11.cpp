#include "../../common/advent_of_code.hpp"
#include <vector>
#include <ranges>
#include "../../util/interval.hpp"
#include <algorithm>
#include <optional>
#include <utility>

// https://adventofcode.com/2026/day/11


struct Instruction {
  std::int64_t x;
  bool remove_acc;

  char operator_;
  std::int64_t compared_value;

  static Instruction from_string(const std::string & line) {
    const auto components = bj::string_split(line, " ");

    // Possible things:
    // acc = acc + X  <=> X + acc
    // acc = X - acc  <=> X - acc

    // Possible conditions :
    // if acc < 460
    // if acc > 460
        
    if (components.size() != 5 && components.size() != 9) throw std::runtime_error("202611 bad input");
    if (components[0] != "acc" || components[1] != "=") throw std::runtime_error("202611 bad input");

    Instruction out;
    if (components[3] == "+") {
      out.remove_acc = false;
      out.x = std::stoll(components[4]);
    } else {
      out.remove_acc = true;
      out.x = std::stoll(components[2]);
    }

    if (components.size() == 5) {
      out.operator_ = '*';
      out.compared_value = 0;
    } else {
      out.operator_ = components[7][0];
      out.compared_value = std::stoll(components[8]);
    }

    return out;
  }

  [[nodiscard]] std::int64_t apply(std::int64_t value) const noexcept {
    if (operator_ == '<') {
      if (value >= compared_value) return value;
    } else if (operator_ == '>') {
      if (value <= compared_value) return value;
    }

    if (remove_acc) {
      return x - value;
    } else {
      return x + value;
    }
  }

  [[nodiscard]] std::pair<
    std::optional<bj::Interval<std::int64_t>>,
    std::optional<bj::Interval<std::int64_t>>
  > reverse_apply(
    bj::Interval<std::int64_t> out
  ) const {
    // There are two possibles values for in:

    // - We applyed the operation
    std::optional<bj::Interval<std::int64_t>> first;
    {
      // after = x - before <=> before = x - after
      bj::Interval<std::int64_t> in = (remove_acc ? -out + x : out + (-x));

      if (operator_ == '<') {
        in.max = std::min(in.max, compared_value - 1);
      } else if (operator_ == '>') {
        in.min = std::max(in.min, compared_value + 1);
      }

      if (in.min <= in.max) {
        first.emplace(in);
      }
    }

    // - We didn't
    std::optional<bj::Interval<std::int64_t>> second;
    if (operator_ != '*') {
      bj::Interval<std::int64_t> in = out; // (remove_acc ? -out : out) + x;

      if (operator_ == '<') {
        in.min = std::max(in.min, compared_value);
      } else if (operator_ == '>') {
        in.max = std::min(in.max, compared_value);
      }

      if (in.min <= in.max) {
        second.emplace(in);
      }
    }

    return {first, second};
  }

};

Output day_2026_11(const std::vector<std::string> & lines, const DayExtraInfo &) {
  std::vector<Instruction> instructions = lines_transform::map<Instruction>(lines, Instruction::from_string);

  const auto part_a = [](std::span<const Instruction> instructions) {
    std::int64_t acc = 2026;

    for (const auto & instruction : instructions) {
      acc = instruction.apply(acc);
    }
    return acc;
  }(instructions);

  const auto part_b = [](std::span<const Instruction> instructions) {
    std::vector<bj::Interval<std::int64_t>> intervals;
    intervals.emplace_back(2026);

    for (const auto & instruction : instructions | std::views::reverse) {
      std::vector<bj::Interval<std::int64_t>> new_intervals;

      for (const auto & interval : intervals) {
        const auto in = instruction.reverse_apply(interval);
        if (in.first) new_intervals.emplace_back(in.first.value());
        if (in.second) new_intervals.emplace_back(in.second.value());
      }

      intervals = std::move(new_intervals);
      bj::Interval<std::int64_t>::simplify(intervals);
    }

    std::int64_t l = 0;
    for (const auto & i : intervals) l += i.length();
    return l;
  }(instructions);

  return Output(part_a, part_b);
}
