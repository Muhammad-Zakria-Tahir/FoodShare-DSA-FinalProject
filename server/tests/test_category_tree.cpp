#include "ds/category_tree.h"
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const char* name) {
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    if (!ok) ++failures;
}

bool same_set(std::vector<uint32_t> a, std::vector<uint32_t> b) {
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    return a == b;
}

struct ExpectedCat {
    uint16_t id;
    std::string name;
    int depth;
};

}  // namespace

int main() {
    CategoryTree tree;

    // 1. Preorder menu check
    auto menu = tree.preorder_menu();
    std::vector<ExpectedCat> expected = {
        {1, "Food", 0},
        {2, "Cooked", 1},
        {3, "Rice dishes", 2},
        {4, "Curries", 2},
        {5, "Roti & bread", 2},
        {6, "Snacks", 1},
        {7, "Bakery", 1},
        {8, "Drinks", 1},
        {9, "Fruits & raw", 1}
    };

    bool menu_ok = (menu.size() == expected.size());
    if (menu_ok) {
        for (size_t i = 0; i < expected.size(); ++i) {
            if (menu[i].id != expected[i].id ||
                menu[i].name != expected[i].name ||
                menu[i].depth != expected[i].depth) {
                menu_ok = false;
                break;
            }
        }
    }
    check(menu_ok, "1. preorder_menu() size 9 and exact (id, name, depth) order");

    // 2. Add listings
    tree.add_listing(3, 101);
    tree.add_listing(4, 102);
    tree.add_listing(7, 103);

    // 3. Subtree of Cooked (2)
    check(same_set(tree.collect_listings_dfs(2), {101, 102}),
          "3. collect_listings_dfs(2) == {101, 102}");

    // 4. Root (1), All (0), and empty Snacks (6)
    check(same_set(tree.collect_listings_dfs(1), {101, 102, 103}),
          "4a. collect_listings_dfs(1) == {101, 102, 103}");
    check(same_set(tree.collect_listings_dfs(0), {101, 102, 103}),
          "4b. collect_listings_dfs(0) == {101, 102, 103}");
    check(tree.collect_listings_dfs(6).empty(),
          "4c. collect_listings_dfs(6) == {}");

    // 5. Remove listing 101 from cat 3
    tree.remove_listing(3, 101);
    check(same_set(tree.collect_listings_dfs(2), {102}),
          "5. after remove_listing(3, 101), collect_listings_dfs(2) == {102}");

    if (failures == 0) {
        std::cout << "All tests passed\n";
        return 0;
    }
    std::cout << failures << " test(s) failed\n";
    return 1;
}