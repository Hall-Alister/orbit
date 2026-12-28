#pragma once

namespace orbit::core {

// Stores caller-defined propellant mass against a caller-defined tank
// capacity. This class defines no fuel type, consumption rate, tank component
// mapping, or propulsion performance.
class PropellantTank final {
public:
    PropellantTank(double capacityKg, double propellantMassKg) noexcept;

    [[nodiscard]] bool isValid() const noexcept;
    [[nodiscard]] bool consume(double massKg) noexcept;
    [[nodiscard]] bool refill(double massKg) noexcept;

    [[nodiscard]] double capacityKg() const noexcept;
    [[nodiscard]] double propellantMassKg() const noexcept;
    [[nodiscard]] double remainingCapacityKg() const noexcept;

private:
    double capacityKg_ = 0.0;
    double propellantMassKg_ = 0.0;
};

} // namespace orbit::core
