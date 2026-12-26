#include "index/index_api.h"
#include "algos/merge_sort.h"
#include "ds/avl.h"
#include "ds/bst.h"
#include "ds/category_tree.h"
#include "geo/haversine.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {
    std::unordered_map<uint32_t, ListingInfo> g_listings;

    ExpiryAVL g_expiry_avl;
    CategoryTree g_categories;
    DonorBST g_donors;

    // TODO Day 7: SkipList g_archive;
    // TODO Day 8: BloomFilter g_dup_bloom, g_ban_bloom;
}

// --------------------------------------------------
// Reset all indexes
// --------------------------------------------------

void idx_reset() {
    g_listings.clear();
    g_expiry_avl.clear();
    g_categories.clear_listings();
    g_donors.clear();
}

// --------------------------------------------------
// Add listing
// --------------------------------------------------

void idx_add_listing(const ListingInfo& item) {
    if (g_listings.find(item.id) != g_listings.end()) {
        idx_update_listing(item);
        return;
    }

    g_listings[item.id] = item;

    if (item.status == 0) {
        g_expiry_avl.insert(item.expiry, item.id);
        g_categories.add_listing(item.category, item.id);
    }
}

// --------------------------------------------------
// Remove listing
// --------------------------------------------------

void idx_remove_listing(uint32_t listing_id) {
    auto it = g_listings.find(listing_id);

    if (it == g_listings.end()) {
        return;
    }

    const ListingInfo& old = it->second;

    if (old.status == 0) {
        g_expiry_avl.remove(old.expiry, listing_id);
        g_categories.remove_listing(old.category, listing_id);
    }

    g_listings.erase(it);
}

// --------------------------------------------------
// Update listing
// --------------------------------------------------

void idx_update_listing(const ListingInfo& item) {
    auto it = g_listings.find(item.id);

    if (it == g_listings.end()) {
        idx_add_listing(item);
        return;
    }

    ListingInfo old = it->second;

    if (old.status == 0) {
        g_expiry_avl.remove(old.expiry, old.id);
        g_categories.remove_listing(old.category, old.id);
    }

    g_listings[item.id] = item;

    if (item.status == 0) {
        g_expiry_avl.insert(item.expiry, item.id);
        g_categories.add_listing(item.category, item.id);
    }
}

// --------------------------------------------------
// Expiry range query
// --------------------------------------------------

std::vector<ListingInfo> idx_range_expiring(int64_t t1, int64_t t2) {
    std::vector<ListingInfo> out;

    auto ids = g_expiry_avl.range(t1, t2);

    for (uint32_t id : ids) {
        auto it = g_listings.find(id);

        if (it != g_listings.end() && it->second.status == 0) {
            out.push_back(it->second);
        }
    }

    return out;
}

// --------------------------------------------------
// Sorted feed
// --------------------------------------------------

std::vector<FeedItem> idx_sorted_feed(
    SortKey key,
    uint16_t category_id,
    bool has_location,
    double user_lat,
    double user_lon,
    double radius_km,
    uint32_t user_id,
    uint8_t role
) {
    std::vector<FeedItem> out;
    std::unordered_set<uint32_t> allowed;

    // Step A: Category filtering

    if (category_id == 0) {
        for (const auto& entry : g_listings) {
            allowed.insert(entry.first);
        }
    } else {
        auto ids = g_categories.collect_listings_dfs(category_id);

        for (uint32_t id : ids) {
            allowed.insert(id);
        }
    }

    // Step B: Role and distance filtering

    for (uint32_t id : allowed) {
        auto it = g_listings.find(id);

        if (it == g_listings.end()) {
            continue;
        }

        const ListingInfo& item = it->second;

        if (item.status != 0) {
            continue;
        }

        double d = has_location
            ? distance_km(
                user_lat,
                user_lon,
                item.lat,
                item.lon
              )
            : 0.0;

        if (role == ROLE_RECEIVER) {
            if (!has_location) {
                continue;
            }

            if (d > radius_km) {
                continue;
            }
        }
        else if (role == ROLE_DONOR) {
            if (item.donor_id != user_id) {
                continue;
            }
        }
        else if (role != ROLE_ADMIN) {
            // Reject unknown roles.
            continue;
        }

        out.push_back(FeedItem{item, d});
    }

    // Step C: Sorting

    if (key == SortKey::ExpirySoonest) {
        merge_sort(out, [](const FeedItem& a, const FeedItem& b) {
            if (a.listing.expiry != b.listing.expiry) {
                return a.listing.expiry < b.listing.expiry;
            }

            return a.listing.id < b.listing.id;
        });
    }
    else if (key == SortKey::MostPortions) {
        merge_sort(out, [](const FeedItem& a, const FeedItem& b) {
            if (a.listing.portions_left != b.listing.portions_left) {
                return a.listing.portions_left > b.listing.portions_left;
            }

            if (a.listing.expiry != b.listing.expiry) {
                return a.listing.expiry < b.listing.expiry;
            }

            return a.listing.id < b.listing.id;
        });
    }
    else if (key == SortKey::Nearest) {
        merge_sort(out, [](const FeedItem& a, const FeedItem& b) {
            if (a.distance_km != b.distance_km) {
                return a.distance_km < b.distance_km;
            }

            if (a.listing.expiry != b.listing.expiry) {
                return a.listing.expiry < b.listing.expiry;
            }

            return a.listing.id < b.listing.id;
        });
    }

    return out;
}

// --------------------------------------------------
// Category menu
// --------------------------------------------------

// Use the exact return type declared in index_api.h.
auto idx_categories() -> decltype(g_categories.preorder_menu()) {
    return g_categories.preorder_menu();
}

// --------------------------------------------------
// Donor BST
// --------------------------------------------------

void idx_add_donor(uint32_t donor_id, const std::string& name) {
    g_donors.insert(donor_id, name);
}

// Use the exact return type declared in index_api.h.
auto idx_donors_by_prefix(const std::string& prefix)
    -> decltype(g_donors.prefix_search(prefix)) {
    return g_donors.prefix_search(prefix);
}

// --------------------------------------------------
// Remaining functions
// --------------------------------------------------

// TODO Day 5: Campus Map
// idx_nearest_node(...) -> return 0;

// TODO Day 5: BFS
// idx_nearby(...) -> return {};

// TODO Day 8: Bloom Filter
// idx_seen_duplicate(...) -> return false;
// idx_mark_duplicate(...) -> empty body;
// idx_banned(...) -> return false;
// idx_mark_banned(...) -> empty body;

// TODO Day 7: Skip List
// idx_add_archive(...) -> empty body;
// idx_archive_range(...) -> return {};