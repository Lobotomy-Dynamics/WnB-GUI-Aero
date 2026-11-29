#pragma once
// Núcleo de Peso y Balance. Sin dependencias de GUI.
// Unidades internas: kg y mm (convertir solo en la interfaz).
#include <string>
#include <vector>

namespace wb {

// ---------- Tren de aterrizaje ----------
enum class GearType { Tricycle, Taildragger, TricycleDualMain };

// Brazos medidos desde el datum (pueden ser negativos).
struct GearConfig {
    GearType type = GearType::Tricycle;
    double mainArm_mm = 0;   // distancia datum -> ruedas principales
    double nosArm_mm  = 0;   // distancia datum -> rueda de nariz
};

// %MAC: posición del CG como porcentaje de la cuerda media aerodinámica.
inline double percentMac(double cg_mm, double lemac_mm, double mac_mm)
{
    return (cg_mm - lemac_mm) / mac_mm * 100.0;
}

// Lecturas de las balanzas durante el pesaje (ya descontada la tara).
struct WeighingData {
    double leftMain_kg = 0;
    double rightMain_kg = 0;
    double nose_kg = 0;
};

struct Point { double cg_mm; double weight_kg; };

// Resultado de peso y centrado.
struct Result {
    double weight_kg = 0;
    double moment_kgmm = 0;
    double cg_mm = 0;
};

// Peso vacío y CG a partir del pesaje (tren triciclo).
Result emptyFromWeighing(const GearConfig& g, const WeighingData& w);

// Punto de pesaje genérico (una rueda): peso medido y brazo.
struct WheelPoint {
    double weight_kg = 0;
    double arm_mm = 0;
};

// Peso vacío y CG a partir de cualquier cantidad de puntos de pesaje.
Result emptyFromPoints(const std::vector<WheelPoint>& points);

// ---------- Estaciones de carga ----------
struct Station {
    std::string name;
    double arm_mm = 0;
    double weight_kg = 0;
    double maxWeight_kg = -1;   // -1 = sin límite propio
};

Result compute(const Result& empty, const std::vector<Station>& stations);
std::vector<std::string> checkStationLimits(const std::vector<Station>& s);

// ---------- Envelope ----------
struct Envelope {
    std::vector<Point> polygon;  // vértices (cg, peso), en orden
    double maxTakeoffWeight_kg = 0;
    bool contains(const Point& p) const;  // borde incluido
};

// Combustible: litros -> kg
double fuelKg(double liters, double density_kg_per_l);

} // namespace wb
