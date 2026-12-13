// Topic 09 - Iterators, algorithms, ranges
// ----------------------------------------
// Concepts:
//   - Iterators generalise pointers: begin() points at the first element, end() one PAST the last
//       [ a  b  c  d ]  _
//         ^              ^
//       begin()        end()
//   - <algorithm>: sort, find, find_if, count_if, transform, remove_if, unique, min/max_element,
//     binary_search, partition, for_each ...   <numeric>: accumulate, iota, inner_product
//   - erase-remove idiom (C++20: std::erase_if)
//   - Prefer algorithms over raw loops: clearer intent, fewer off-by-one bugs
//   - C++20 ranges: std::ranges::sort(v); lazy views: v | views::filter(...) | views::transform(...)
#include "topics.hpp"

#include <algorithm>
#include <numeric>
#include <ranges>
#include <vector>

void topic_09_algorithms_ranges() {
    using learn::sub;
    learn::title("09 Algorithms and ranges");

    std::vector<int> v(10);
    std::iota(v.begin(), v.end(), 1);                          // 1..10

    sub("accumulate, count_if, find_if");
    int total = std::accumulate(v.begin(), v.end(), 0);
    auto evens = std::count_if(v.begin(), v.end(), [](int x) { return x % 2 == 0; });
    auto it = std::find_if(v.begin(), v.end(), [](int x) { return x * x > 40; });
    std::cout << "  sum=" << total << " evens=" << evens << " first x with x*x>40 = " << *it << '\n';
    EXPECT(total == 55 && evens == 5 && *it == 7);

    sub("transform and min/max");
    std::vector<int> squares(v.size());
    std::transform(v.begin(), v.end(), squares.begin(), [](int x) { return x * x; });
    auto [mn, mx] = std::minmax_element(squares.begin(), squares.end());
    EXPECT(*mn == 1 && *mx == 100);

    sub("erase-remove idiom and std::erase_if");
    std::vector<int> w = v;
    w.erase(std::remove_if(w.begin(), w.end(), [](int x) { return x % 3 == 0; }), w.end());
    std::vector<int> w2 = v;
    std::erase_if(w2, [](int x) { return x % 3 == 0; });        // C++20 one-liner
    EXPECT(w.size() == 7 && w == w2);

    sub("sort, unique, binary_search");
    std::vector<int> d{5, 3, 5, 1, 3, 9};
    std::sort(d.begin(), d.end());
    d.erase(std::unique(d.begin(), d.end()), d.end());
    std::cout << "  sorted unique:";
    for (int x : d) std::cout << ' ' << x;
    std::cout << '\n';
    EXPECT(d == (std::vector<int>{1, 3, 5, 9}) && std::binary_search(d.begin(), d.end(), 5));

    sub("C++20 ranges and lazy views");
    auto pipeline = v | std::views::filter([](int x) { return x % 2 == 1; })
                      | std::views::transform([](int x) { return x * 10; })
                      | std::views::take(3);
    std::vector<int> out;
    for (int x : pipeline) out.push_back(x);        // views are lazy: work happens here
    std::cout << "  odd * 10, first 3:";
    for (int x : out) std::cout << ' ' << x;
    std::cout << '\n';
    EXPECT(out == (std::vector<int>{10, 30, 50}));
    std::ranges::sort(d, std::greater<>{});
    EXPECT(d.front() == 9);
}
