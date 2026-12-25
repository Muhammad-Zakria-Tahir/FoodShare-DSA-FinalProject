#include "merge_sort.h"
#include <algorithm>
#include <iostream>
#include <random>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const char* name) {
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    if (!ok) ++failures;
}

void test_small() {
    std::vector<int> v{5, 2, 4, 2, 1};
    merge_sort(v, [](int a, int b) { return a < b; });

    const std::vector<int> expected{1, 2, 2, 4, 5};
    check(v == expected, "small example {5,2,4,2,1} -> {1,2,2,4,5}");
}

struct Pair {
    int key;
    int id;
};

void test_stability() {
    // (2,1) must stay before (2,2)
    std::vector<Pair> v{{2, 1}, {1, 3}, {2, 2}, {2, 4}, {1, 5}};

   merge_sort(v, [](const Pair& a, const Pair& b) { return a.key < b.key; });

    bool ok = v.size() == 5 &&
              v[0].key == 1 && v[0].id == 3 &&
              v[1].key == 1 && v[1].id == 5 &&
              v[2].key == 2 && v[2].id == 1 &&
              v[3].key == 2 && v[3].id == 2 &&
              v[4].key == 2 && v[4].id == 4;

    check(ok, "stability: key=2 ids stay 1 before 2 before 4");
}

void test_random() {
    constexpr int n = 100000;

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(-1000000, 1000000);

    std::vector<int> a(n);
    for (int& x : a) x = dist(rng);

    std::vector<int> b = a;

    auto cmp = [](int x, int y) { return x < y; };

   merge_sort(a, cmp);
    std::sort(b.begin(), b.end(), cmp);

    check(a == b, "random 100000 ints match std::sort");
}

}  // namespace

int main() {
    test_small();
    test_stability();
    test_random();

    if (failures == 0) {
        std::cout << "All tests passed\n";
        return 0;
    }
    std::cout << failures << " test(s) failed\n";
    return 1;
}