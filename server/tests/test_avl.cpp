#include "ds/avl.h"
#include <cstdint>
#include <iostream>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const char* name) {
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    if (!ok) ++failures;
}

}  // namespace

int main() {
    // 1. Rotation cases (LL, RR, LR, RL)
    {
        ExpiryAVL t;
        t.debug_rotations = true;
        std::cout << "--- Expect LL ---\n";
        t.insert(30, 1); t.insert(20, 2); t.insert(10, 3);
        check(t.tree_height() == 2, "1a. LL rotation keeps height 2");

        t.clear();
        std::cout << "--- Expect RR ---\n";
        t.insert(10, 1); t.insert(20, 2); t.insert(30, 3);
        check(t.tree_height() == 2, "1b. RR rotation keeps height 2");

        t.clear();
        std::cout << "--- Expect LR ---\n";
        t.insert(30, 1); t.insert(10, 2); t.insert(20, 3);
        check(t.tree_height() == 2, "1c. LR rotation keeps height 2");

        t.clear();
        std::cout << "--- Expect RL ---\n";
        t.insert(10, 1); t.insert(30, 2); t.insert(20, 3);
        check(t.tree_height() == 2, "1d. RL rotation keeps height 2");
    }

    // 2. Duplicate expiry with different listing IDs + range query
    {
        ExpiryAVL t;
        t.insert(100, 1);
        t.insert(200, 2);
        t.insert(200, 5);  // same expiry, different id
        t.insert(300, 3);
        t.insert(400, 4);

        const std::vector<uint32_t> expected = {2, 5, 3};
        check(t.range(200, 300) == expected,
              "2. range(200, 300) == {2, 5, 3} (sorted, handles ties)");

        // 3. Duplicate exact (expiry, id) ignored
        t.insert(200, 2);
        check(t.range(200, 300) == expected,
              "3. exact duplicate (200, 2) ignored");

        // 4. Remove node and re-check range
        t.remove(200, 2);
        const std::vector<uint32_t> after_rm = {5, 3};
        check(t.range(200, 300) == after_rm,
              "4. remove(200, 2) leaves {5, 3} in range(200, 300)");
    }

    // 5. Balanced height under sorted inserts (1000 items -> height <= 14)
    {
        ExpiryAVL t;
        for (int i = 1; i <= 1000; ++i) {
            t.insert(i * 10, static_cast<uint32_t>(i));
        }
        check(t.tree_height() <= 14,
              "5. 1000 sorted inserts stay balanced (height <= 14)");
        check(t.range(100, 150) == std::vector<uint32_t>({10, 11, 12, 13, 14, 15}),
              "6. range(100, 150) matches {10..15}");

        t.clear();
        check(t.tree_height() == 0 && t.range(0, 100000).empty(),
              "7. clear() resets height to 0 and empties tree");
    }

    if (failures == 0) {
        std::cout << "All tests passed\n";
        return 0;
    }
    std::cout << failures << " test(s) failed\n";
    return 1;
}