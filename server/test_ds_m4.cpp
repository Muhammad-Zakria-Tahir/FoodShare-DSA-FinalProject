#include <cassert>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include "ds/dyn_array.h"
#include "ds/hash_table.h"

int main() {
    // 1. Dynamic Array test (Task A3: 10,000 inserts)
    {
        DynArray<int> arr;
        assert(arr.empty() && arr.capacity() == 8);

        for (int i = 0; i < 10000; i++) {
            arr.push_back(i * 3);
        }
        assert(arr.size() == 10000);
        assert(arr.at(0) == 0);
        assert(arr.at(5432) == 5432 * 3);
        assert(arr.at(9999) == 9999 * 3);
        assert(arr.capacity() >= 10000);

        // Remove element 1 and check elements shifted left
        assert(arr.remove_at(1));
        assert(arr.size() == 9999);
        assert(arr.at(0) == 0);
        assert(arr.at(1) == 6); // was element 2

        // Check out-of-range throws a clean error
        bool caught = false;
        try {
            arr.at(99999);
        } catch (const std::out_of_range&) {
            caught = true;
        }
        assert(caught);

        // Check copying does not affect original
        DynArray<int> copy = arr;
        copy.at(0) = 777;
        assert(arr.at(0) == 0);

        std::cout << "DynArray OK | size=" << arr.size()
                  << " | capacity=" << arr.capacity() << "\n";
    }

    // 2. Hash Table test (Task A4: 5,000 keys + multiple rehashes)
    {
        HashTable<uint32_t> users;
        for (int i = 0; i < 5000; i++) {
            users.insert("user_" + std::to_string(i), (uint32_t)i);
        }
        assert(users.size() == 5000);
        assert(users.rehashes() >= 5); // 16 -> 32 -> 64 -> ... -> 8192

        // Every single key must still be found after all rehashes
        for (int i = 0; i < 5000; i++) {
            uint32_t found_val = 0;
            assert(users.get("user_" + std::to_string(i), found_val));
            assert(found_val == (uint32_t)i);
        }

        // Updating an existing key should not change size
        users.insert("user_42", 99999);
        uint32_t updated = 0;
        assert(users.size() == 5000);
        assert(users.get("user_42", updated) && updated == 99999);

        // Delete 1,000 keys; remaining 4,000 must still be found past tombstones
        for (int i = 0; i < 1000; i++) {
            assert(users.remove("user_" + std::to_string(i)));
        }
        assert(users.size() == 4000);
        for (int i = 0; i < 1000; i++) {
            assert(!users.contains("user_" + std::to_string(i)));
        }
        for (int i = 1000; i < 5000; i++) {
            assert(users.contains("user_" + std::to_string(i)));
        }

        // Check missing key returns false
        assert(!users.contains("nobody_here"));

        std::cout << "HashTable OK | size=" << users.size()
                  << " | capacity=" << users.capacity()
                  << " | rehashes=" << users.rehashes()
                  << " | collisions=" << users.collisions() << "\n";
    }

    // 3. Separate users + sessions instances + tombstone cleanup
    {
        HashTable<uint32_t> users;
        HashTable<uint32_t> sessions;

        users.insert("ali", 1);
        sessions.insert("a1b2c3d4e5f6a1b2c3d4e5f6a1b2c3d4", 1);

        uint32_t uid = 0;
        assert(users.get("ali", uid) && uid == 1);
        assert(sessions.get("a1b2c3d4e5f6a1b2c3d4e5f6a1b2c3d4", uid) && uid == 1);

        // Insert & remove many short-lived sessions; capacity should stay small
        for (int i = 0; i < 500; i++) {
            std::string tok = "tok_" + std::to_string(i);
            sessions.insert(tok, (uint32_t)(i + 10));
            assert(sessions.remove(tok));
        }
        assert(sessions.size() == 1);
        assert(sessions.capacity() <= 64);

        // Copy safety check
        HashTable<uint32_t> copy = users;
        copy.insert("sara", 2);
        assert(!users.contains("sara"));
    }

    std::cout << "ALL MODULE 4 TESTS PASSED!\n";
    return 0;
}
