#include "geo/haversine.h"
#include <cmath>
#include <iostream>

namespace {

int failures = 0;

void check_near(double actual, double expected, double tolerance, const char* name) {
    bool ok = std::fabs(actual - expected) <= tolerance;
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << name
              << " (got " << actual << " km, expected " << expected << " km)\n";
    if (!ok) ++failures;
}

}  // namespace

int main() {
    check_near(distance_km(0.0, 0.0, 0.0, 0.0), 0.0, 1e-6, "(0,0) to (0,0)");
    check_near(distance_km(0.0, 0.0, 1.0, 0.0), 111.195, 0.5, "(0,0) to (1,0)");
    check_near(distance_km(0.0, 0.0, 0.0, 1.0), 111.195, 0.5, "(0,0) to (0,1)");

    double london_paris = 343.56;
    check_near(distance_km(51.5074, -0.1278, 48.8566, 2.3522),
               london_paris, london_paris * 0.01, "London to Paris");

    if (failures == 0) {
        std::cout << "All tests passed\n";
        return 0;
    }
    std::cout << failures << " test(s) failed\n";
    return 1;
}