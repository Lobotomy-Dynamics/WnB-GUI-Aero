#ifndef WB_UNITS_HPP
#define WB_UNITS_HPP

#pragma once
// Conversión de unidades. El núcleo trabaja en kg y mm;
// estas funciones se usan solo para mostrar o ingresar datos.
namespace wb {

constexpr double KG_PER_LB = 0.45359237;   // exacto por definición
constexpr double MM_PER_IN = 25.4;         // exacto por definición

constexpr double kgToLb(double kg) { return kg / KG_PER_LB; }
constexpr double lbToKg(double lb) { return lb * KG_PER_LB; }
constexpr double mmToIn(double mm) { return mm / MM_PER_IN; }
constexpr double inToMm(double in) { return in * MM_PER_IN; }

// Momento: kg·mm -> lb·in
constexpr double momentToLbIn(double kgmm) { return kgToLb(kgmm) / MM_PER_IN; }

// Un valor mostrado en ambos sistemas
struct Dual {
    double metric;    // kg o mm
    double imperial;  // lb o in
};
constexpr Dual weightDual(double kg) { return { kg, kgToLb(kg) }; }
constexpr Dual armDual(double mm)    { return { mm, mmToIn(mm) }; }

} // namespace wb

#endif // WB_UNITS_HPP
