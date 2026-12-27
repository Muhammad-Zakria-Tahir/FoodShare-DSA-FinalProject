#include <iostream>
#include "engine/engine.h"
#include "storage/archive_api.h"

int main() {
    Engine engine;
    Request req;
    req.type = RequestType::GET_LISTINGS;
    req.user_id = 1;
    req.role = 0;
    req.lat = 31.5204;
    req.lon = 74.3587;
    req.has_location = true;

    Result res = engine.execute(req);
    std::cout << "Engine status: " << res.status_code << " | " << res.message
              << " | " << res.payload << "\n";

    ArchiveRecord rec;
    rec.id = 42;
    ArchiveRef ref = archive_append(rec);
    std::cout << "Archive read: " << archive_read(ref.offset, ref.length) << "\n";
    return 0;
}
