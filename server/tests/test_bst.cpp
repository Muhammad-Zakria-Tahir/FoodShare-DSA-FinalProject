#include "ds/bst.h"
#include <iostream>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const char* name) {
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    if (!ok) ++failures;
}

}  // namespace

int main() {
    DonorBST bst;

    // Insert in unsorted order (+ duplicate "Canteen B")
    bst.insert(1, "Canteen B");
    bst.insert(2, "Hostel Mess");
    bst.insert(3, "Cafe One");
    bst.insert(4, "Bakery");
    bst.insert(5, "campus Grill");
    bst.insert(6, "Canteen B");  // duplicate check

    const std::vector<std::string> all_expected = {
        "Bakery", "Cafe One", "campus Grill", "Canteen B", "Hostel Mess"
    };
    const std::vector<std::string> ca_expected = {
        "Cafe One", "campus Grill", "Canteen B"
    };

    // 1. In-order traversal
    check(bst.inorder() == all_expected,
          "1. inorder() size 5 and alphabetical");

    // 2. Search (case-insensitive & missing)
    check(bst.search("cafe one") == true,
          "2a. search(\"cafe one\") == true");
    check(bst.search("Missing") == false,
          "2b. search(\"Missing\") == false");

    // 3. Prefix search lowercase
    check(bst.prefix_search("ca") == ca_expected,
          "3. prefix_search(\"ca\") == {\"Cafe One\", \"campus Grill\", \"Canteen B\"}");

    // 4. Prefix search uppercase
    check(bst.prefix_search("CA") == ca_expected,
          "4. prefix_search(\"CA\") matches same 3 names");

    // 5. Empty prefix returns all 5
    check(bst.prefix_search("") == all_expected,
          "5. prefix_search(\"\") returns all 5 names");

    // 6. Non-matching prefix
    check(bst.prefix_search("z").empty(),
          "6. prefix_search(\"z\") == {}");

    // 7. Clear empties the tree
    bst.clear();
    check(bst.inorder().empty(),
          "7. after clear(), inorder().empty()");

    if (failures == 0) {
        std::cout << "All tests passed\n";
        return 0;
    }
    std::cout << failures << " test(s) failed\n";
    return 1;
}