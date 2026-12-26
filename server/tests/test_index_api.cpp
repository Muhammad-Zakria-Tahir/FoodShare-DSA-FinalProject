#include "index/index_api.h"

#include <cassert>
#include <iostream>
#include <vector>

ListingInfo make_listing(
    uint32_t id,
    uint32_t donor,
    uint16_t category,
    int64_t expiry,
    int portions,
    double lat,
    double lon
) {
    ListingInfo item{};

    item.id = id;
    item.donor_id = donor;
    item.category = category;
    item.expiry = expiry;
    item.portions_left = portions;
    item.lat = lat;
    item.lon = lon;
    item.status = 0;

    return item;
}

bool contains_id(
    const std::vector<ListingInfo>& listings,
    uint32_t id
) {
    for (const auto& item : listings) {
        if (item.id == id) {
            return true;
        }
    }

    return false;
}

bool feed_contains(
    const std::vector<FeedItem>& feed,
    uint32_t id
) {
    for (const auto& item : feed) {
        if (item.listing.id == id) {
            return true;
        }
    }

    return false;
}

int main() {
    idx_reset();

    ListingInfo a = make_listing(
        1, 10, 3, 1000, 5,
        31.5204, 74.3587
    );

    ListingInfo b = make_listing(
        2, 20, 7, 500, 2,
        31.4826, 74.3030
    );

    ListingInfo c = make_listing(
        3, 10, 4, 200, 8,
        31.6550, 74.3587
    );

    idx_add_listing(a);
    idx_add_listing(b);
    idx_add_listing(c);

    // Test 1: Expiry range
    {
        auto results = idx_range_expiring(0, 600);

        assert(results.size() == 2);
        assert(contains_id(results, 2));
        assert(contains_id(results, 3));
    }

    // Test 2: Receiver radius
    {
        auto feed = idx_sorted_feed(
            SortKey::Nearest,
            0,
            true,
            31.5204,
            74.3587,
            10.0,
            99,
            ROLE_RECEIVER
        );

        assert(feed.size() == 2);
        assert(feed_contains(feed, 1));
        assert(feed_contains(feed, 2));
        assert(!feed_contains(feed, 3));
    }

    // Test 3: Receiver without location
    {
        auto feed = idx_sorted_feed(
            SortKey::Nearest,
            0,
            false,
            0,
            0,
            10.0,
            99,
            ROLE_RECEIVER
        );

        assert(feed.empty());
    }

    // Test 4: Donor sees only own listings
    {
        auto feed = idx_sorted_feed(
            SortKey::ExpirySoonest,
            0,
            false,
            0,
            0,
            10.0,
            10,
            ROLE_DONOR
        );

        assert(feed.size() == 2);
        assert(feed_contains(feed, 1));
        assert(feed_contains(feed, 3));
        assert(!feed_contains(feed, 2));
    }

    // Test 5: Expiry sorting
    {
        auto feed = idx_sorted_feed(
            SortKey::ExpirySoonest,
            0,
            false,
            0,
            0,
            10.0,
            0,
            ROLE_ADMIN
        );

        assert(feed.size() == 3);
        assert(feed[0].listing.id == 3);
        assert(feed[1].listing.id == 2);
        assert(feed[2].listing.id == 1);
    }

    // Test 6: Portion sorting
    {
        auto feed = idx_sorted_feed(
            SortKey::MostPortions,
            0,
            false,
            0,
            0,
            10.0,
            0,
            ROLE_ADMIN
        );

        assert(feed.size() == 3);
        assert(feed[0].listing.id == 3);
        assert(feed[1].listing.id == 1);
        assert(feed[2].listing.id == 2);
    }

    // Test 7: Duplicate add must not duplicate indexes
    {
        idx_add_listing(a);

        auto results = idx_range_expiring(0, 2000);

        assert(results.size() == 3);
    }

    // Test 8: Updating expiry removes old AVL entry
    {
        a.expiry = 3000;
        idx_update_listing(a);

        auto old_range = idx_range_expiring(900, 1100);
        auto new_range = idx_range_expiring(2900, 3100);

        assert(!contains_id(old_range, 1));
        assert(contains_id(new_range, 1));
    }

    // Test 9: Finished listing disappears
    {
        b.status = 1;
        idx_update_listing(b);

        auto results = idx_range_expiring(0, 4000);

        assert(!contains_id(results, 2));
    }

    // Test 10: Removing listing
    {
        idx_remove_listing(3);

        auto results = idx_range_expiring(0, 4000);

        assert(!contains_id(results, 3));
    }

    // Test 11: Reset removes all listings
    {
        idx_reset();

        auto results = idx_range_expiring(0, 4000);

        assert(results.empty());
    }

    std::cout << "All index API tests passed!\n";

    return 0;
}