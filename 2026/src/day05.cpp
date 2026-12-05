#include "../../common/advent_of_code.hpp"
#include <vector>
#include <variant>
#include <set>

// https://adventofcode.com/2026/day/5

using Int = long long int;

namespace {


struct DigitButton {
  int digit;

  [[nodiscard]] Int operator()(Int v) const {
    return v * 10 + digit;
  }
};

struct TimesButton {
  int value;

  [[nodiscard]] Int operator()(Int v) const {
    return v * value;
  }
};

struct DivideButton {
  int value;

  [[nodiscard]] Int operator()(Int v) const {
    return v / value;
  }
};

struct ReplaceButton {
  int a;
  int b;

  [[nodiscard]] Int operator()(Int v) const {
    if (v == 0) {
      if (a == v) {
        return b;
      } else {
        return 0;
      }
    }

    Int out = 0;
    Int times = 1;

    while (v != 0) {
      int seen = v % 10;
      v /= 10;

      if (seen == a) {
        seen = b;
      }

      out += seen * times;
      times *= 10;
    }
    return out;
  }
};

struct OctButton {
  [[nodiscard]] Int operator()(Int v) const {
    Int out = 0;

    Int times = 1;
    while (v != 0) {
      out += (v % 8) * times;
      v /= 8;

      times *= 10;
    }
    return out;
  }
};

struct BkspButton {
  [[nodiscard]] Int operator()(Int v) const {
    return v / 10;
  }
};

using Button = std::variant<DigitButton, TimesButton, DivideButton, ReplaceButton, OctButton, BkspButton>;

Button create_button(std::string s) {
  s = s.substr(1, s.size() - 2);

  if (s == "oct") {
    return OctButton{};
  }

  if (s == "bksp") {
    return BkspButton{};
  }

  // Pretty sure I have somewhere a regex based thing that does it for me

  if (s[0] == '*') {
    return TimesButton{ std::stoi(s.substr(1)) };
  }

  if (s[0] == '/') {
    return DivideButton{ std::stoi(s.substr(1)) };
  }

  if (size_t arrow = s.find("->"); arrow != std::string::npos) {
    return ReplaceButton{
      std::stoi(s),
      std::stoi(s.substr(arrow + 2))
    };
  }

  return DigitButton{std::stoi(s)};
}


///////////////////////////////////////////////////////////////////////////////

class ParralelUniverses {
  std::array<bool, 10000> known_values_small;
  std::set<Int> known_values_big;
  std::vector<Int> new_values;
  Int sum_of_known_values = 0;

  std::vector<Button> buttons;

public:
  explicit ParralelUniverses(std::vector<Button> buttons) {
    known_values_small.fill(false);
    known_values_small[0] = true;
    new_values.emplace_back(0);
    this->buttons = std::move(buttons);
  }

  void press_all_the_buttons() {
    press_all_the_buttons_impl<false>();
  }

  void press_all_the_buttons_but_there_are_max_4_digits_on_my_screen() {
    press_all_the_buttons_impl<true>();
  }

  [[nodiscard]] Int get_sum_of_known_values() const { return sum_of_known_values; }


private:
  template<bool max_four_digits>
  void press_all_the_buttons_impl() {
    std::vector<Int> new_new_values;

    for (Int new_value : new_values) {
      for (const auto & button : buttons) {
        Int new_new_value = std::visit([&](auto & button) { return button(new_value); }, button);

        if (new_new_value < 10000) {
          if (known_values_small[new_new_value]) continue;
          known_values_small[new_new_value] = true;
        } else {
          if (max_four_digits) continue;
          if (known_values_big.contains(new_new_value)) continue;
          known_values_big.emplace(new_new_value);
        }

        new_new_values.emplace_back(new_new_value);
        sum_of_known_values += new_new_value;
      }
    }

    new_values = new_new_values;
  }
};


}



Output day_2026_05(const std::vector<std::string> & lines, const DayExtraInfo &) {
  // Boring input processing
  std::vector<std::string> buttons_str = bj::string_split(lines[0], " ");

  std::vector<Button> buttons;
  for (const auto & button_str : buttons_str) {
    buttons.emplace_back(create_button(button_str));
  }

  // Part A: max 3 button presses
  ParralelUniverses part_a{ buttons };
  for (size_t i = 1; i <= 3; ++i) {
    part_a.press_all_the_buttons();
  }

  // Part B: Press A as much as you want but max 4 digits so do it until stable
  ParralelUniverses part_b{ buttons };
  while (true) {
    Int previous = part_b.get_sum_of_known_values();
    part_b.press_all_the_buttons_but_there_are_max_4_digits_on_my_screen();
    if (previous == part_b.get_sum_of_known_values()) {
      break;
    }
  }

  // Profit
  return Output(part_a.get_sum_of_known_values(), part_b.get_sum_of_known_values());
}
