#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Matches listings.bin (plus donor_name filled by A from users).
// All timestamps are Unix epoch seconds (seconds since 1 Jan 1970).
struct ListingInfo {
    uint32_t id = 0;
    uint32_t donor_id = 0;
    std::string donor_name;
    std::string title;
    std::string description;
    uint16_t pickup_node = 0;
    uint16_t category = 0;
    uint16_t portions_total = 0;
    uint16_t portions_left = 0;
    int64_t created = 0;
    int64_t prepared_on = 0;
    int64_t expiry = 0;
    uint8_t status = 0; // 0=active, 1=finished, 2=expired, 3=deleted
};

// Matches 24-byte archive.idx record.
struct ArchiveEntry {
    uint32_t id = 0;
    uint64_t offset = 0;
    uint32_t length = 0;
    int64_t finished_time = 0;
};

struct CategoryItem {
    uint16_t id = 0;
    std::string name;
    int depth = 0; // for indented filter menu
};

enum class SortKey {
    ExpirySoonest,
    MostPortions,
    Nearest
};

// Reset all in-memory indexes (used before Engine::load() rebuild).
void idx_reset();

// Listings (keeps AVL, category listings, Bloom duplicate filter in sync).
void idx_add_listing(const ListingInfo& item);
void idx_remove_listing(uint32_t listing_id);

// Feed & search queries (all read-only inside the worker thread).
std::vector<ListingInfo> idx_range_expiring(int64_t t1, int64_t t2);
std::vector<ListingInfo> idx_nearby(uint16_t from_node);
std::vector<ListingInfo> idx_sorted_feed(SortKey key, uint16_t category_id, uint16_t from_node = 0);
std::vector<CategoryItem> idx_categories();

// Donor BST directory.
void idx_add_donor(uint32_t donor_id, const std::string& name);
std::vector<std::string> idx_donors_by_prefix(const std::string& prefix);

// Bloom filter fast checks (A confirms against real data on true).
bool idx_seen_duplicate(const std::string& title, uint16_t pickup_node, int64_t prepared_on);
void idx_mark_duplicate(const std::string& title, uint16_t pickup_node, int64_t prepared_on);
bool idx_banned(const std::string& name);
void idx_mark_banned(const std::string& name);

// Archive skip list (populated from archive.idx on start and on archive append).
void idx_add_archive(const ArchiveEntry& entry);
std::vector<ArchiveEntry> idx_archive_range(int64_t t1, int64_t t2);