#include "../utils/wb_core.hpp"
#include "../utils/wb_units.hpp"
#include <cstdio>
#include <cassert>
#include <cmath>
using namespace wb;

static bool near(double a, double b, double t = 1e-6) { return std::fabs(a - b) < t; }

int main() {
    // Datum 0; principales a 1000 mm, nariz a -400 mm (ejemplo ficticio)
    GearConfig g; g.mainArm_mm = 1000; g.nosArm_mm = -400;
    WeighingData w{ 300, 305, 150 };
    Result e = emptyFromWeighing(g, w);
    assert(near(e.weight_kg, 755));
    assert(near(e.moment_kgmm, 605*1000 + 150*(-400)));   // 545000
    assert(near(e.cg_mm, 545000.0/755.0));

    // Conversiones
    assert(near(kgToLb(1), 2.2046226218, 1e-9));
    assert(near(mmToIn(25.4), 1.0));
    assert(near(lbToKg(kgToLb(123.4)), 123.4));
    assert(near(inToMm(mmToIn(987.6)), 987.6));

    std::vector<Station> st = {
        {"Pilotos", 900, 160, 400},
        {"Combustible", 1100, fuelKg(100, 0.72), -1},
        {"Equipaje", 1800, 20, 25},
    };
    Result r = compute(e, st);
    std::printf("Peso:    %.1f kg  |  %.1f lb\n", r.weight_kg, kgToLb(r.weight_kg));
    std::printf("CG:      %.1f mm  |  %.2f in\n", r.cg_mm, mmToIn(r.cg_mm));
    std::printf("Momento: %.0f kg.mm  |  %.0f lb.in\n", r.moment_kgmm, momentToLbIn(r.moment_kgmm));
    std::puts("\nEstaciones:");
    for (const auto& s : st)
        std::printf("  %-12s brazo %7.1f mm | %6.2f in   peso %6.1f kg | %6.1f lb\n",
                    s.name.c_str(), s.arm_mm, mmToIn(s.arm_mm), s.weight_kg, kgToLb(s.weight_kg));
    std::puts("");

    std::printf("Peso: %.1f kg  CG: %.1f mm\n", r.weight_kg, r.cg_mm);

    std::puts("Todos los tests OK");
    std::puts("\nPresione Enter para salir...");
    std::getchar();
}
