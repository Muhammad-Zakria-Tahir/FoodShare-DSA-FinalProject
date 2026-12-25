#pragma once
#include <cstdint>
#include <string>
#include <vector>

// =====================================================================
// index_api.h  -  contract between Partner A (engine) and Partner B (index)
// Owner: B.  Change only by agreement with A.
// All timestamps are Unix epoch seconds (seconds since 1 Jan 1970).
// All functions run inside A's single worker thread, so no locks needed.
// Distances use distance_km() from server/geo/haversine.h (owned by B).
// =====================================================================

// Role byte stored in users.bin. A and B must agree on these numbers.
constexpr uint8_t ROLE_RECEIVER = 0;
constexpr uint8_t ROLE_DONOR    = 1;
constexpr uint8_t ROLE_ADMIN    = 2;

// Matches listings.bin (donor_name is filled in by A from the users table).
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
    uint8_t status = 0;      // 0=active, 1=finished, 2=expired, 3=deleted
    double lat = 0.0;        // donor's pickup pin (decimal degrees)
    double lon = 0.0;
};

// One feed row: the listing plus how far it is from the viewer.
struct FeedItem {
    ListingInfo listing;
    double distance_km = 0.0;   // 0 if the viewer has no location
};

// Matches the 24-byte archive.idx record.
struct ArchiveEntry {
    uint32_t id = 0;
    uint64_t offset = 0;
    uint32_t length = 0;
    int64_t finished_time = 0;
};

struct CategoryItem {
    uint16_t id = 0;
    std::string name;
    int depth = 0;           // 0 = top level; used to indent the filter menu
};

enum class SortKey {
    ExpirySoonest,
    MostPortions,
    Nearest                  // by Haversine distance from the viewer
};

// ---------------------------------------------------------------------
// Start-up
// ---------------------------------------------------------------------
// Clear all in-memory indexes (called before Engine::load() refills them).
void idx_reset();

// ---------------------------------------------------------------------
// Listings (keeps the AVL tree, category lookup and Bloom filter in sync)
// ---------------------------------------------------------------------
void idx_add_listing(const ListingInfo& item);
void idx_update_listing(const ListingInfo& item);   // portions or status changed
void idx_remove_listing(uint32_t listing_id);       // expired, finished or deleted

// Pin to nearest landmark. A calls this when saving pickup_node on POST /listings.
uint16_t idx_nearest_node(double lat, double lon);

// ---------------------------------------------------------------------
// Feed and search (read-only)
// ---------------------------------------------------------------------
// Listings expiring between t1 and t2 (AVL range query).
std::vector<ListingInfo> idx_range_expiring(int64_t t1, int64_t t2);

// BFS from a landmark: fewest hops first. Handler gets from_node via idx_nearest_node.
std::vector<ListingInfo> idx_nearby(uint16_t from_node);

// Main feed. Rules applied inside:
//   receiver: only active listings within radius_km of (user_lat, user_lon)
//   donor:    only their own listings (donor_id == user_id)
//   admin:    all active listings
// The handler (not this function) returns 400 if a receiver has no location.
// category_id = 0 means "all"; otherwise includes sub-categories (DFS).
std::vector<FeedItem> idx_sorted_feed(
    SortKey key,
    uint16_t category_id,
    bool has_location,
    double user_lat,
    double user_lon,
    double radius_km,
    uint32_t user_id,
    uint8_t role
);

std::vector<CategoryItem> idx_categories();

// ---------------------------------------------------------------------
// Donor directory (BST)
// ---------------------------------------------------------------------
void idx_add_donor(uint32_t donor_id, const std::string& name);
std::vector<std::string> idx_donors_by_prefix(const std::string& prefix);

// ---------------------------------------------------------------------
// Bloom filter fast checks.
// true means "maybe"; A must confirm against the real data before rejecting.
// ---------------------------------------------------------------------
bool idx_seen_duplicate(const std::string& title, uint16_t pickup_node, int64_t prepared_on);
void idx_mark_duplicate(const std::string& title, uint16_t pickup_node, int64_t prepared_on);
bool idx_banned(const std::string& name);
void idx_mark_banned(const std::string& name);

// ---------------------------------------------------------------------
// Archive skip list (filled from archive.idx at start and on each archive append)
// ---------------------------------------------------------------------
void idx_add_archive(const ArchiveEntry& entry);
std::vector<ArchiveEntry> idx_archive_range(int64_t t1, int64_t t2);