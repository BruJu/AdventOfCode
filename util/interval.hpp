#include <algorithm>

namespace bj {

template<typename Int>
struct Interval {
    Int min;
    Int max;

    explicit Interval(Int v) : min(v), max(v) {}

    Interval(Int min, Int max) : min(min), max(max) {
        if (this->min > this->max) {
            std::swap(this->min, this->max);
        }
    }

    [[nodiscard]] Interval operator+(Int value) const {
        return Interval(min + value, max + value);
    }

    [[nodiscard]] Interval operator-() const {
        return Interval(-max, -min);
    }



    [[nodiscard]] bool contains(Int value) const noexcept {
        return min <= value && value <= max;
    }

    [[nodiscard]] bool try_fuse(const Interval & other) {
        if (other.max + 1 < min || other.min > max + 1) {
            return false;
        }

        min = std::min(min, other.min);
        max = std::max(max, other.max);
        return true;
    }

    [[nodiscard]] std::int64_t length() const {
        return static_cast<std::int64_t>(max) - static_cast<std::int64_t>(min) + 1;
    }


    static void simplify(std::vector<Interval<Int>> & ranges) {
        std::sort(ranges.begin(), ranges.end(),
            [](Interval<Int> a, Interval<Int> b) {
                return std::pair(a.min, a.max) < std::pair(b.min, b.max);
            }
        );

        while (true) {
            const size_t size_before = ranges.size();

            for (auto it = ranges.begin(); it != ranges.end(); ++it) {
                auto it2 = it + 1;
                while (it2 != ranges.end()) {
                    if (it->try_fuse(*it2)) {
                        it2 = ranges.erase(it2);
                    } else {
                        ++it2;
                    }
                }
            }

            size_t size_after = ranges.size();

            if (size_before == size_after) {
                break;
            }
        }
    }
};


}
