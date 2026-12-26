#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

#include "index/index_api.h" // Provides CategoryItem

struct CatNode {
    uint16_t id = 0;
    std::string name;
    CatNode* first_child = nullptr;
    CatNode* next_sibling = nullptr;
    std::vector<uint32_t> listing_ids;
};

class CategoryTree {
private:
    CatNode* root_ = nullptr;

    void build_default() {
        root_ = new CatNode();

        root_->id = 1;
        root_->name = "Food";

        add_category(1, 2, "Cooked");
        add_category(2, 3, "Rice dishes");
        add_category(2, 4, "Curries");
        add_category(2, 5, "Roti & bread");
        add_category(1, 6, "Snacks");
        add_category(1, 7, "Bakery");
        add_category(1, 8, "Drinks");
        add_category(1, 9, "Fruits & raw");
    }

    void destroy(CatNode* cur) {
        if (!cur) return;

        destroy(cur->first_child);
        destroy(cur->next_sibling);

        delete cur;
    }

    CatNode* find_node(CatNode* cur, uint16_t id) const {
        if (!cur) return nullptr;

        if (cur->id == id) return cur;

        CatNode* found = find_node(cur->first_child, id);

        if (found) return found;

        return find_node(cur->next_sibling, id);
    }

    void preorder_helper(
        const CatNode* cur,
        int depth,
        std::vector<CategoryItem>& out
    ) const {
        if (!cur) return;

        out.push_back(CategoryItem{cur->id, cur->name, depth});

        preorder_helper(cur->first_child, depth + 1, out);
        preorder_helper(cur->next_sibling, depth, out);
    }

    void dfs_subtree(
        const CatNode* cur,
        std::vector<uint32_t>& out
    ) const {
        if (!cur) return;

        for (uint32_t id : cur->listing_ids) {
            out.push_back(id);
        }

        const CatNode* child = cur->first_child;

        while (child != nullptr) {
            dfs_subtree(child, out);
            child = child->next_sibling;
        }
    }

    // Clears listing IDs from every category node.
    // Preserves the complete category hierarchy.
    void clear_listings_helper(CatNode* cur) {
        if (!cur) return;

        cur->listing_ids.clear();

        clear_listings_helper(cur->first_child);
        clear_listings_helper(cur->next_sibling);
    }

public:
    CategoryTree() {
        build_default();
    }

    ~CategoryTree() {
        destroy(root_);
    }

    // Prevent accidental copying of raw pointers.
    CategoryTree(const CategoryTree&) = delete;
    CategoryTree& operator=(const CategoryTree&) = delete;

    bool add_category(
        uint16_t parent_id,
        uint16_t id,
        const std::string& name
    ) {
        CatNode* parent = find_node(root_, parent_id);

        if (!parent) return false;

        if (find_node(root_, id) != nullptr) return false;

        CatNode* node = new CatNode();

        node->id = id;
        node->name = name;

        if (parent->first_child == nullptr) {
            parent->first_child = node;
        }
        else {
            CatNode* c = parent->first_child;

            while (c->next_sibling != nullptr) {
                c = c->next_sibling;
            }

            c->next_sibling = node;
        }

        return true;
    }

    std::vector<CategoryItem> preorder_menu() const {
        std::vector<CategoryItem> out;

        preorder_helper(root_, 0, out);

        return out;
    }

    void add_listing(uint16_t category_id, uint32_t listing_id) {
        CatNode* node = find_node(root_, category_id);

        if (!node) return;

        for (uint32_t id : node->listing_ids) {
            if (id == listing_id) {
                return;
            }
        }

        node->listing_ids.push_back(listing_id);
    }

    void remove_listing(uint16_t category_id, uint32_t listing_id) {
        CatNode* node = find_node(root_, category_id);

        if (!node) return;

        for (std::size_t i = 0; i < node->listing_ids.size(); ++i) {
            if (node->listing_ids[i] == listing_id) {
                node->listing_ids.erase(
                    node->listing_ids.begin() + i
                );

                break;
            }
        }
    }

    std::vector<uint32_t> collect_listings_dfs(
        uint16_t category_id
    ) const {
        std::vector<uint32_t> out;

        const CatNode* start =
            (category_id == 0)
                ? root_
                : find_node(root_, category_id);

        if (start != nullptr) {
            dfs_subtree(start, out);
        }

        return out;
    }

    // Called by idx_reset() in index_api.cpp.
    // Removes all listing IDs but keeps all categories.
    void clear_listings() {
        clear_listings_helper(root_);
    }
};