#pragma once

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

struct ExpiryKey {
    int64_t expiry = 0;
    uint32_t listing_id = 0;

    bool operator<(const ExpiryKey& other) const {
        if (expiry != other.expiry)
            return expiry < other.expiry;

        return listing_id < other.listing_id;
    }

    bool operator==(const ExpiryKey& other) const {
        return expiry == other.expiry &&
               listing_id == other.listing_id;
    }
};

struct AVLNode {
    ExpiryKey key;
    int height = 1;
    AVLNode* left = nullptr;
    AVLNode* right = nullptr;
};

class ExpiryAVL {
public:
    ExpiryAVL() = default;

    ~ExpiryAVL() {
        clear();
    }

    ExpiryAVL(const ExpiryAVL&) = delete;
    ExpiryAVL& operator=(const ExpiryAVL&) = delete;

    // Enable rotation messages for viva demonstrations.
    bool debug_rotations = false;

    void insert(int64_t expiry, uint32_t listing_id) {
        ExpiryKey key{expiry, listing_id};
        root_ = insert_node(root_, key);
    }

    void remove(int64_t expiry, uint32_t listing_id) {
        ExpiryKey key{expiry, listing_id};
        root_ = remove_node(root_, key);
    }

    std::vector<uint32_t> range(int64_t t1, int64_t t2) const {
        std::vector<uint32_t> out;
        range_helper(root_, t1, t2, out);
        return out;
    }

    int tree_height() const {
        return height(root_);
    }

    void clear() {
        destroy(root_);
        root_ = nullptr;
    }

private:
    AVLNode* root_ = nullptr;

    // --------------------------------------------------
    // HEIGHT AND BALANCE
    // --------------------------------------------------

    static int height(const AVLNode* n) {
        return n ? n->height : 0;
    }

    static void update_height(AVLNode* n) {
        n->height = 1 + std::max(
            height(n->left),
            height(n->right)
        );
    }

    static int balance(const AVLNode* n) {
        return height(n->left) - height(n->right);
    }

    // --------------------------------------------------
    // ROTATIONS
    // --------------------------------------------------

    static AVLNode* rotate_right(AVLNode* y) {
        AVLNode* x = y->left;
        AVLNode* T2 = x->right;

        x->right = y;
        y->left = T2;

        update_height(y);
        update_height(x);

        return x;
    }

    static AVLNode* rotate_left(AVLNode* x) {
        AVLNode* y = x->right;
        AVLNode* T2 = y->left;

        y->left = x;
        x->right = T2;

        update_height(x);
        update_height(y);

        return y;
    }

    // --------------------------------------------------
    // REBALANCING
    // --------------------------------------------------

    AVLNode* rebalance(AVLNode* n) {
        update_height(n);

        int bf = balance(n);

        // Left-heavy subtree
        if (bf > 1) {

            // LL case
            if (balance(n->left) >= 0) {
                if (debug_rotations) {
                    std::cout << "[AVL] LL rotation\n";
                }

                return rotate_right(n);
            }

            // LR case
            else {
                if (debug_rotations) {
                    std::cout << "[AVL] LR rotation\n";
                }

                n->left = rotate_left(n->left);
                return rotate_right(n);
            }
        }

        // Right-heavy subtree
        if (bf < -1) {

            // RR case
            if (balance(n->right) <= 0) {
                if (debug_rotations) {
                    std::cout << "[AVL] RR rotation\n";
                }

                return rotate_left(n);
            }

            // RL case
            else {
                if (debug_rotations) {
                    std::cout << "[AVL] RL rotation\n";
                }

                n->right = rotate_right(n->right);
                return rotate_left(n);
            }
        }

        return n;
    }

    // --------------------------------------------------
    // INSERTION
    // --------------------------------------------------

    AVLNode* insert_node(
        AVLNode* cur,
        const ExpiryKey& key
    ) {
        if (!cur) {
            return new AVLNode{
                key, 1, nullptr, nullptr
            };
        }

        if (key < cur->key) {
            cur->left = insert_node(cur->left, key);
        }
        else if (cur->key < key) {
            cur->right = insert_node(cur->right, key);
        }
        else {
            // Exact duplicate: do not insert again.
            return cur;
        }

        return rebalance(cur);
    }

    // --------------------------------------------------
    // DELETION
    // --------------------------------------------------

    static AVLNode* min_node(AVLNode* cur) {
        while (cur->left) {
            cur = cur->left;
        }

        return cur;
    }

    AVLNode* remove_node(
        AVLNode* cur,
        const ExpiryKey& key
    ) {
        if (!cur) {
            return nullptr;
        }

        if (key < cur->key) {
            cur->left = remove_node(cur->left, key);
        }
        else if (cur->key < key) {
            cur->right = remove_node(cur->right, key);
        }
        else {
            // Node found.

            // Case 1: Zero or one child
            if (!cur->left || !cur->right) {
                AVLNode* child = cur->left
                    ? cur->left
                    : cur->right;

                delete cur;
                return child;
            }

            // Case 2: Two children
            AVLNode* succ = min_node(cur->right);

            cur->key = succ->key;

            cur->right = remove_node(
                cur->right,
                succ->key
            );
        }

        return rebalance(cur);
    }

    // --------------------------------------------------
    // EXPIRY RANGE SEARCH
    // --------------------------------------------------

    static void range_helper(
        const AVLNode* cur,
        int64_t t1,
        int64_t t2,
        std::vector<uint32_t>& out
    ) {
        if (!cur) {
            return;
        }

        // Search left subtree when relevant.
        if (cur->key.expiry >= t1) {
            range_helper(cur->left, t1, t2, out);
        }

        // Include listings within the expiry interval.
        if (cur->key.expiry >= t1 &&
            cur->key.expiry <= t2) {

            out.push_back(cur->key.listing_id);
        }

        // Search right subtree when relevant.
        if (cur->key.expiry <= t2) {
            range_helper(cur->right, t1, t2, out);
        }
    }

    // --------------------------------------------------
    // MEMORY CLEANUP
    // --------------------------------------------------

    static void destroy(AVLNode* cur) {
        if (!cur) {
            return;
        }

        destroy(cur->left);
        destroy(cur->right);

        delete cur;
    }
};