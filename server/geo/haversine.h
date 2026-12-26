#pragma once
#include <cmath>
inline double distance_km(double lat1, double lon1, double lat2, double lon2)
{
    
    const double R = 6371; // Earth's radius in kilometers
    double dlat = (lat2 - lat1) * M_PI / 180.0;
    double dlon = (lon2 - lon1) * M_PI / 180.0;
    double a = std::sin(dlat / 2) * std::sin(dlat / 2) +std::cos(lat1 * M_PI / 180.0) * std::cos(lat2 * M_PI / 180.0) *std::sin(dlon / 2) * std::sin(dlon / 2);
    if (a < 0.0) 
    a = 0.0;
    if (a > 1.0)
    a = 1.0;
    double c = 2 * std::atan2(std::sqrt(a), std::sqrt(1 - a));
    return R * c;
}