#include "../../common/advent_of_code.hpp"
#include <vector>
#include <ranges>
#include "../../util/instruction_reader.hpp"
#include "../../util/position.hpp"
#include <iostream>
#include <queue>
#include <set>


// https://adventofcode.com/2026/day/9

constexpr auto FOUR_DIRECTIONS = { bj::Direction::Left, bj::Direction::Right, bj::Direction::Down, bj::Direction::Top };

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

static
long long int get_cost(std::span<const std::string> grid) {
  long long int res = 0;
  for (size_t y = 0; y != grid.size(); ++y) {
    for (size_t x = 0; x != grid[y].size(); ++x) {
      int cost = get_cost(grid[y][x]);
      res += cost * ( 1  + static_cast<long long int>(x) * 1000 + static_cast<long long int>(y));
    }
  }

  return res;
}

static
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

static
void corner_completion(std::vector<std::string> & grid) {
  constexpr auto get = [](const std::vector<std::string> & grid, bj::Position p) -> char {
    if (p.is_out_of_bound(grid)) return '#';
    return grid[p.y][p.x];
  };

  while (true) {
    bool stable = true;

    for (size_t y = 0; y != grid.size(); ++y) {
      for (size_t x = 0; x != grid[y].size(); ++x) {
        if (grid[y][x] != '.') continue;
        bj::Position p = bj::Position::from(x, y);

        bad_static_vector<bj::Direction, 4> yes;
        bad_static_vector<bj::Direction, 4> no;

        
        for (bj::Direction d : FOUR_DIRECTIONS) {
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
          for (bj::Direction d : FOUR_DIRECTIONS) {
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


struct Circuit {
  enum class Status { Close, Unknown, Open };

  struct Slot {
    bool is_damaged = false;
    Status up = Status::Unknown;
    Status down = Status::Unknown;
    Status left = Status::Unknown;
    Status right = Status::Unknown;

    [[nodiscard]] char to_char() const {
      if (is_damaged) return '#';
      const bool u = up == Status::Open;
      const bool d = down == Status::Open;
      const bool l = left == Status::Open;
      const bool r = right == Status::Open;

      if (u && d) return '|';
      if (u && l) return 'J';
      if (u && r) return 'L';
      if (d && l) return '7';
      if (d && r) return 'F';
      if (l && r) return '-';
      return '.';
    }

    [[nodiscard]] bool is_solved() const {
      size_t yes = 0;
      size_t no = 0;
      for (Status s : { up, down, left, right }) {
        if (s == Status::Close) ++no;
        if (s == Status::Open) ++yes;
      }

      if (yes + no != 4) return false;

      return !is_bad() && to_char() != '.';
    }

    [[nodiscard]] bool is_bad() const {
      if (is_damaged) return false;
      size_t yes = 0;
      size_t no = 0;
      for (Status s : { up, down, left, right }) {
        if (s == Status::Close) ++no;
        if (s == Status::Open) ++yes;
      }
      return no > 2 || yes > 2;
    }

    bool stabilize() {
      size_t yes = 0;
      size_t no = 0;
      for (Status s : { up, down, left, right }) {
        if (s == Status::Close) ++no;
        if (s == Status::Open) ++yes;
      }

      if ((yes != 2 && no != 2) || (yes + no == 4)) return false;

      // One of them is equal to two.

      const auto finish = [&](Status & s) {
        if (s != Status::Unknown) return;
        if (yes == 2) s = Status::Close;
        if (no == 2) s = Status::Open;
      };
      finish(up);
      finish(down);
      finish(left);
      finish(right);
      return true;
    }
  };

  std::vector<std::vector<Slot>> slots;

  explicit Circuit(const std::vector<std::string> & lines) {
    for (const std::string & line : lines) {
      auto & slot_line = slots.emplace_back();
      slot_line.resize(line.size(), {});
    }

    // Border
    for (auto & slot_line : slots) {
      slot_line.front().left = Status::Close;
      slot_line.back().right = Status::Close;
    }
    for (size_t i = 0; i != slots[0].size(); ++i) {
      slots.front()[i].up = Status::Close;
      slots.back()[i].down = Status::Close;
    }

    // Known things
    for (size_t y = 0; y != slots.size(); ++y) {
      for (size_t x = 0; x != slots[0].size(); ++x) {
        Slot & s = slots[y][x];

        char c = lines[y][x];
        if (c == '#') {
          s.is_damaged = true;
          s.left = s.right = s.up = s.down = Status::Close;
        }
        if (connected_from(c, bj::Direction::Top)) s.up = Status::Open;
        if (connected_from(c, bj::Direction::Down)) s.down = Status::Open;
        if (connected_from(c, bj::Direction::Left)) s.left = Status::Open;
        if (connected_from(c, bj::Direction::Right)) s.right = Status::Open;
      }
    }    
  }

  struct CircuitStatus {
    // Why is std::variant so horrible syntaxicly wise
    bool bad;
    bool solved;
    bj::Position unsolved_position;

    static CircuitStatus make_bad() { return CircuitStatus{ true, false, bj::Position{ 0, 0  } }; }
    static CircuitStatus make_solved() { return CircuitStatus{ false, true, bj::Position{ 0, 0  } }; }
    static CircuitStatus make_unsolved(bj::Position p) { return CircuitStatus{ false, false, p }; }
  };

  bool is_oob(bj::Position n) const { return n.is_out_of_bound(slots); }

  CircuitStatus solve_as_much_as_possible() {
    std::queue<bj::Position> to_explore;

    bool is_bad = false;

    const auto merge = [&is_bad](Status & a, Status & b) {
      if (a == b) return false;
      if (a != Status::Unknown && b != Status::Unknown) {
        is_bad = true;
        return false;
      }
      if (a == Status::Unknown) a = b;
      if (b == Status::Unknown) b = a;
      return true;
    };

    for (size_t y = 0; y != slots.size(); ++y) {
      for (size_t x = 0; x != slots[0].size(); ++x) {
        const auto pos = bj::Position::from(x, y);
        to_explore.emplace(pos);
      }
    }

    while (!to_explore.empty()) {
      if (is_bad) break;

      bool changed = false;

      bj::Position pos = to_explore.front();
      to_explore.pop();

      Slot & slot = slots[pos.y][pos.x];

      if (slot.is_solved()) continue;

      changed |= slots[pos.y][pos.x].stabilize();

      // Update the slot with neighbours

      if (bj::Position other = pos + bj::Position{ +1,  0 }; !is_oob(other)) {
        Slot & other_slot = slots[other.y][other.x];
        changed |= merge(slot.right, other_slot.left);
      }

      if (bj::Position other = pos + bj::Position{ -1,  0 }; !is_oob(other)) {
        Slot & other_slot = slots[other.y][other.x];
        changed |= merge(slot.left, other_slot.right);
      }

      if (bj::Position other = pos + bj::Position{ 0, +1 }; !is_oob(other)) {
        Slot & other_slot = slots[other.y][other.x];
        changed |= merge(slot.down, other_slot.up);
      }

      if (bj::Position other = pos + bj::Position{ 0, -1 }; !is_oob(other)) {
        Slot & other_slot = slots[other.y][other.x];
        changed |= merge(slot.up, other_slot.down);
      }

      changed |= slots[pos.y][pos.x].stabilize();

      if (slot.is_bad()) return CircuitStatus::make_bad();

      if (changed) {
        pos.for_each_neighbour([&](bj::Position n) {
          if (is_oob(n)) return;
          to_explore.emplace(n);
        });
      }
    }

    if (is_bad) {
      return CircuitStatus{ true, false };
    }

    const auto sit = evaluate_situation();
    if (sit == EvalSituation::Ok) {
      return CircuitStatus::make_solved();
    } else if (sit == EvalSituation::Impossible) {
      return CircuitStatus::make_bad();
    }

    std::optional<std::pair<bj::Position, int>> less_unknown;

    for (size_t y = 0; y != slots.size(); ++y) {
      for (size_t x = 0; x != slots[0].size(); ++x) {
        Slot & s = slots[y][x];

        if (s.is_bad()) return CircuitStatus::make_bad();

        if (!s.is_solved()) {

          int u = 0;
          for (Status s : { s.down, s.up, s.left, s.right }) {
            if (s == Status::Unknown) {
              ++u;
            }
          }

          if (!less_unknown || less_unknown->second > u) {
            less_unknown = std::pair(bj::Position::from(x, y), u);

            if (u == 1) return CircuitStatus::make_unsolved(less_unknown->first);
          }
          

        }
      }
    }

    if (less_unknown) {
      return CircuitStatus::make_unsolved(less_unknown->first);
    }

    // should not fall here

    return CircuitStatus{ false, true };
  }

  [[nodiscard]] bool is_in_circuit(const bj::Position start_pos, std::set<bj::Position> * s) const {
    bj::Kitten hello_kitty{ start_pos, bj::Direction::Top };
    const Slot & kitty_starting_slot = slots[hello_kitty.position.y][hello_kitty.position.x];

    char c = kitty_starting_slot.to_char();
    if (c == '.') return false;

    if (s) s->emplace(start_pos);
    for (const auto dir : FOUR_DIRECTIONS) {
      if (connected_from(kitty_starting_slot.to_char(), dir)) {
        hello_kitty.direction = dir;
        break;
      }
    }

    while (true) {
      hello_kitty.advance();

      if (hello_kitty.position == start_pos) {
        return true;
      }


      const Slot & current_slot = slots[hello_kitty.position.y][hello_kitty.position.x];
      char c = current_slot.to_char();
      if (c == '.') return false;


      if (s) s->emplace(hello_kitty.position);

      if (!connected_from(c, bj::opposite(hello_kitty.direction))) {
        throw std::runtime_error("was not connected from arrival");
      }


      for (const auto dir : FOUR_DIRECTIONS) {
        if (connected_from(current_slot.to_char(), dir) && dir != bj::opposite(hello_kitty.direction)) {
          hello_kitty.direction = dir;
          break;
        }
      }
    }



  }


  enum class EvalSituation {
    Impossible,
    IncompleteGrid,
    Ok
  };

  EvalSituation evaluate_situation() {
    std::set<bj::Position> explored;
    bool found_a_circuit = false;
    bool at_least_one_dot = false;

    for (size_t y = 0; y != slots.size(); ++y) {
      for (size_t x = 0; x != slots[0].size(); ++x) {
        bj::Position pos = bj::Position::from(x, y);

        if (explored.contains(pos)) continue;

        if (slots[y][x].is_damaged) {
          explored.emplace(pos);
          continue;
        }

        if (slots[y][x].to_char() == '.') {
          at_least_one_dot = true;
          continue;
        }

        const bool o = is_in_circuit(pos, &explored);

        if (o) {
          if (found_a_circuit) {
            return EvalSituation::Impossible;
          } else {
            found_a_circuit = true;
          }
        } else {
          // at least one dot
        }
      }
    }

    if (found_a_circuit) {
      if (explored.size() != slots.size() * slots[0].size()) return EvalSituation::Impossible;
      else return EvalSituation::Ok;
    } else {
      // Missing dot (i guess)
      if (!at_least_one_dot) throw std::runtime_error("????");
      return EvalSituation::IncompleteGrid;
    }
  }


  static std::optional<Circuit> backtrack_solve(const std::vector<std::string> & lines) {
    return backtrack_solve(Circuit(lines));
  }

  [[nodiscard]] std::vector<std::string> to_vec_str() const {
    std::vector<std::string> retval;

    for (const auto & slot_line : slots) {
      retval.emplace_back();
      for (const Slot & slot : slot_line) {
        retval.back() += slot.to_char();
      }
    }

    return retval;
  }

private:
  static std::optional<Circuit> backtrack_solve(Circuit circuit) {
    CircuitStatus status = circuit.solve_as_much_as_possible();

    if (status.bad) {
      return std::nullopt;
    }

    if (status.solved) {
      return circuit;
    }

    bj::Position unsolved_pos = status.unsolved_position;

    Circuit copy = circuit;

    Slot & s1 = circuit.slots[unsolved_pos.y][unsolved_pos.x];
    Slot & s2 = copy.slots[unsolved_pos.y][unsolved_pos.x];

    if (s1.up == Status::Unknown) {
      s1.up = Status::Open;
      s2.up = Status::Close;
    } else if (s1.down == Status::Unknown) {
      s1.down = Status::Open;
      s2.down = Status::Close;
    } else if (s1.left == Status::Unknown) {
      s1.left = Status::Open;
      s2.left = Status::Close;
    } else {
      s1.right = Status::Open;
      s2.right = Status::Close;
    }

    return backtrack_solve(std::move(circuit)).or_else([&](){ return backtrack_solve(std::move(copy)); });
  }

};

Output day_2026_09(const std::vector<std::string> & lines, const DayExtraInfo &) {
  std::vector<std::string> grid = lines;
  corner_completion(grid);
  const long long int part_a = get_cost(grid);

  const auto solution = Circuit::backtrack_solve(grid);

  std::string part_b = "Could not solve";
  if (solution) {
    std::vector<std::string> solved_grid = solution->to_vec_str();
    part_b = std::to_string(get_cost(solved_grid));
  }

  return Output(part_a, part_b);
}
