#pragma once

#include <string>

// Our own Hash Table using Linear Probing + Rehashing at load factor 0.7 (Checklist #10).
// Keys are strings (e.g., username or session token). Value type V is templated.
template <typename V>
class HashTable {
public:
    HashTable(int start_capacity = 16) {
        if (start_capacity < 4) {
            start_capacity = 16;
        }
        table_capacity_ = start_capacity;
        used_count_ = 0;
        occupied_count_ = 0;
        rehash_count_ = 0;
        collision_count_ = 0;
        table_ = new Entry[table_capacity_];
    }

    ~HashTable() {
        delete[] table_;
    }

    // Copy constructor so copying a HashTable never double-deletes memory.
    HashTable(const HashTable& other) {
        table_capacity_ = other.table_capacity_;
        used_count_ = other.used_count_;
        occupied_count_ = other.occupied_count_;
        rehash_count_ = other.rehash_count_;
        collision_count_ = other.collision_count_;
        table_ = new Entry[table_capacity_];
        for (int i = 0; i < table_capacity_; i++) {
            table_[i] = other.table_[i];
        }
    }

    // Copy assignment operator.
    HashTable& operator=(const HashTable& other) {
        if (this == &other) {
            return *this;
        }
        Entry* new_table = new Entry[other.table_capacity_];
        for (int i = 0; i < other.table_capacity_; i++) {
            new_table[i] = other.table_[i];
        }
        delete[] table_;
        table_ = new_table;
        table_capacity_ = other.table_capacity_;
        used_count_ = other.used_count_;
        occupied_count_ = other.occupied_count_;
        rehash_count_ = other.rehash_count_;
        collision_count_ = other.collision_count_;
        return *this;
    }

    // Insert a new key->value pair, or update value if key already exists.
    // Average time: O(1). Worst case when rehashing: O(n).
    void insert(const std::string& key, const V& value) {
        // Step 1: If the key is already inside, just update its value.
        int existing = find_slot(key);
        if (existing != -1) {
            table_[existing].value = value;
            return;
        }

        // Step 2: Check load factor (0.7).
        // If (full + deleted) hits 70%, rehash to keep searching fast.
        if ((double)(occupied_count_ + 1) / table_capacity_ >= 0.7) {
            if ((double)(used_count_ + 1) / table_capacity_ >= 0.7) {
                rehash(table_capacity_ * 2); // Really getting full -> double capacity
            } else {
                rehash(table_capacity_);     // Mostly tombstones -> clean them out
            }
        }

        // Step 3: Probe forward from hash index until we find a free slot.
        int index = hash_string(key, table_capacity_);
        int first_deleted = -1;

        for (int step = 0; step < table_capacity_; step++) {
            if (table_[index].state == EMPTY) {
                break;
            }
            if (table_[index].state == DELETED && first_deleted == -1) {
                first_deleted = index; // Remember first reusable tombstone
            }
            collision_count_++;
            index = (index + 1) % table_capacity_;
        }

        // Reuse an earlier tombstone if we saw one; otherwise use the EMPTY slot.
        int spot = (first_deleted != -1) ? first_deleted : index;
        if (table_[spot].state == EMPTY) {
            occupied_count_++;
        }

        table_[spot].key = key;
        table_[spot].value = value;
        table_[spot].state = FULL;
        used_count_++;
    }

    // Look up a key. If found, writes into out_value and returns true.
    bool get(const std::string& key, V& out_value) const {
        int slot = find_slot(key);
        if (slot == -1) {
            return false;
        }
        out_value = table_[slot].value;
        return true;
    }

    bool contains(const std::string& key) const {
        return find_slot(key) != -1;
    }

    // Remove a key by marking its slot DELETED (tombstone) so probing chains stay unbroken.
    bool remove(const std::string& key) {
        int slot = find_slot(key);
        if (slot == -1) {
            return false;
        }
        table_[slot].state = DELETED;
        table_[slot].key.clear();
        table_[slot].value = V{};
        used_count_--;
        return true;
    }

    void clear() {
        for (int i = 0; i < table_capacity_; i++) {
            table_[i].state = EMPTY;
            table_[i].key.clear();
            table_[i].value = V{};
        }
        used_count_ = 0;
        occupied_count_ = 0;
    }

    int size() const { return used_count_; }
    int capacity() const { return table_capacity_; }
    int rehashes() const { return rehash_count_; }
    int collisions() const { return collision_count_; }
    double load_factor() const { return (double)used_count_ / table_capacity_; }

private:
    enum SlotState {
        EMPTY = 0,   // Never used -> search can stop here
        FULL = 1,    // Currently holds a live key/value
        DELETED = 2  // Was removed -> search must keep stepping past this slot
    };

    struct Entry {
        std::string key;
        V value = V{};
        SlotState state = EMPTY;
    };

    Entry* table_;
    int table_capacity_;
    int used_count_;      // Count of FULL slots only
    int occupied_count_;  // Count of FULL + DELETED slots
    int rehash_count_;
    int collision_count_;

    // Classic djb2 string hash: easy to trace, spreads strings well.
    int hash_string(const std::string& key, int cap) const {
        unsigned long hash = 5381;
        for (size_t i = 0; i < key.size(); i++) {
            unsigned char ch = (unsigned char)key[i];
            hash = hash * 33 + ch;
        }
        return (int)(hash % (unsigned long)cap);
    }

    // Returns the array index holding `key`, or -1 if not found.
    int find_slot(const std::string& key) const {
        int index = hash_string(key, table_capacity_);

        for (int step = 0; step < table_capacity_; step++) {
            if (table_[index].state == EMPTY) {
                return -1; // Hit an empty slot -> key cannot be further down
            }
            if (table_[index].state == FULL && table_[index].key == key) {
                return index;
            }
            index = (index + 1) % table_capacity_; // Wrap around to start of array
        }
        return -1;
    }

    // Build a fresh table of size `new_capacity` and re-insert all FULL entries.
    // Any DELETED tombstones are automatically dropped.
    void rehash(int new_capacity) {
        Entry* old_table = table_;
        int old_capacity = table_capacity_;

        table_ = new Entry[new_capacity];
        table_capacity_ = new_capacity;
        used_count_ = 0;
        occupied_count_ = 0;
        rehash_count_++;

        for (int i = 0; i < old_capacity; i++) {
            if (old_table[i].state == FULL) {
                int index = hash_string(old_table[i].key, table_capacity_);
                while (table_[index].state == FULL) {
                    index = (index + 1) % table_capacity_;
                }
                table_[index].key = old_table[i].key;
                table_[index].value = old_table[i].value;
                table_[index].state = FULL;
                used_count_++;
                occupied_count_++;
            }
        }

        delete[] old_table;
    }
};
