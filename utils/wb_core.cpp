#include "wb_core.hpp"
#include <cmath>

namespace wb {

Result emptyFromWeighing(const GearConfig& g, const WeighingData& w) {
    Result r;
    const double main = w.leftMain_kg + w.rightMain_kg;
    r.weight_kg   = main + w.nose_kg;
    r.moment_kgmm = main * g.mainArm_mm + w.nose_kg * g.nosArm_mm;
    r.cg_mm = (r.weight_kg > 0) ? r.moment_kgmm / r.weight_kg : 0;
    return r;
}

Result emptyFromPoints(const std::vector<WheelPoint>& pts) {
    Result r;
    for (const auto& p : pts) {
        r.weight_kg   += p.weight_kg;
        r.moment_kgmm += p.weight_kg * p.arm_mm;
    }
    r.cg_mm = (r.weight_kg > 0) ? r.moment_kgmm / r.weight_kg : 0;
    return r;
}

Result compute(const Result& empty, const std::vector<Station>& st) {
    Result r = empty;
    for (const auto& s : st) {
        r.weight_kg   += s.weight_kg;
        r.moment_kgmm += s.weight_kg * s.arm_mm;
    }
    r.cg_mm = (r.weight_kg > 0) ? r.moment_kgmm / r.weight_kg : 0;
    return r;
}

std::vector<std::string> checkStationLimits(const std::vector<Station>& s) {
    std::vector<std::string> out;
    for (const auto& x : s)
        if (x.maxWeight_kg >= 0 && x.weight_kg > x.maxWeight_kg)
            out.push_back("Excede el límite en: " + x.name);
    return out;
}

double fuelKg(double liters, double density) { return liters * density; }

} // namespace wb
