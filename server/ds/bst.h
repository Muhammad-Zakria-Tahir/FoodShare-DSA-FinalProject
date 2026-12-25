#pragma once

#include <cctype>
#include <cstdint>
#include <string>
#include <vector>

struct DonorNode {
    std::string key;
    std::string name;
    uint32_t donor_id = 0;
    DonorNode* left = nullptr;
    DonorNode* right = nullptr;
};

class DonorBST {
public:
    DonorBST() = default;

    ~DonorBST() {
        clear();
    }

    DonorBST(const DonorBST&) = delete;
    DonorBST& operator=(const DonorBST&) = delete;

    void insert(uint32_t donor_id, const std::string& name) {
        std::string key = to_lower(name);
        root_ = insert_node(root_, donor_id, key, name);
    }

    bool search(const std::string& name) const {
        return search_node(root_, to_lower(name));
    }

    std::vector<std::string> inorder() const {
        std::vector<std::string> out;
        inorder_helper(root_, out);
        return out;
    }

    std::vector<std::string> prefix_search(const std::string& prefix) const {
        std::string p = to_lower(prefix);

        if (p.empty()) {
            return inorder();
        }

        std::vector<std::string> out;
        prefix_helper(root_, p, out);
        return out;
    }

    void clear() {
        destroy(root_);
        root_ = nullptr;
    }

private:
    DonorNode* root_ = nullptr;

    static std::string to_lower(const std::string& s) {
        std::string result;

        for (char c : s) {
            result += static_cast<char>(
                std::tolower(static_cast<unsigned char>(c))
            );
        }

        return result;
    }

    static void destroy(DonorNode* cur) {
        if (!cur) {
            return;
        }

        destroy(cur->left);
        destroy(cur->right);

        delete cur;
    }

    DonorNode* insert_node(
        DonorNode* cur,
        uint32_t donor_id,
        const std::string& key,
        const std::string& name
    ) {
        if (!cur) {
            return new DonorNode{
                key, name, donor_id, nullptr, nullptr
            };
        }

        if (key < cur->key) {
            cur->left = insert_node(
                cur->left, donor_id, key, name
            );
        }
        else if (key > cur->key) {
            cur->right = insert_node(
                cur->right, donor_id, key, name
            );
        }
        else {
            cur->donor_id = donor_id;
            cur->name = name;
        }

        return cur;
    }

    static bool search_node(
        const DonorNode* cur,
        const std::string& key
    ) {
        if (!cur) {
            return false;
        }

        if (key == cur->key) {
            return true;
        }

        if (key < cur->key) {
            return search_node(cur->left, key);
        }

        return search_node(cur->right, key);
    }

    static void inorder_helper(
        const DonorNode* cur,
        std::vector<std::string>& out
    ) {
        if (!cur) {
            return;
        }

        inorder_helper(cur->left, out);

        out.push_back(cur->name);

        inorder_helper(cur->right, out);
    }

    static void prefix_helper(
        const DonorNode* cur,
        const std::string& p,
        std::vector<std::string>& out
    ) {
        if (!cur) {
            return;
        }

        bool matches = (cur->key.rfind(p, 0) == 0);

        if (matches || cur->key > p) {
            prefix_helper(cur->left, p, out);
        }

        if (matches) {
            out.push_back(cur->name);
        }

        if (matches || cur->key < p) {
            prefix_helper(cur->right, p, out);
        }
    }
};