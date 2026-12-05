#include "../../common/advent_of_code.hpp"
#include <vector>

// https://adventofcode.com/2026/day/4

// I first had a solution in which I generated all the possible instructions by growing the list
// until one fitted. It didn't pass part B so I removed it as the optimized function can also solve part A.

// I tried passing a temporary string to not reallocate in the is_valid_solution but it makes the code slower.

static
long long int find_printer(const std::string & barcode) {
  if (barcode.size() == 0) return 0;

  // Instead of having a list of candidates, we keep the ? in the printer.
  // We replace locally the ? the first time we need to assign it to a value.

  constexpr auto is_valid_solution = [] (std::string candidate, const std::string & barcode) {
    for (size_t i = 0; i != barcode.size(); ++i) {
      char & printer_letter = candidate[i % candidate.size()];

      if (barcode[i] == '?') {
        continue;
      } else if (printer_letter == '?') {
        printer_letter = barcode[i];
      } else if (printer_letter != barcode[i]) {
        return false;
      }
    }
    return true;
  };
  

  // Try all possible size until one fits
  long long int n = 1;
  while (true) {
    if (is_valid_solution(barcode.substr(0, n), barcode)) {
      return n;
    }

    ++n;
  }
}

Output day_2026_04(const std::vector<std::string> & lines, const DayExtraInfo &) {
  long long int part_a = 0;
  std::string all;

  for (const std::string & line : lines) {
    part_a += find_printer(line);

    all += line;
  }

  long long int part_b = find_printer(all);

  return Output(part_a, part_b);
}
