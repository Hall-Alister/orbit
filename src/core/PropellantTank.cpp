#include "PropellantTank.h"

#include <cmath>

namespace orbit::core {

PropellantTank::PropellantTank(
    double capacityKg,
    double propellantMassKg
) noexcept
    : capacityKg_(capacityKg),
      propellantMassKg_(propellantMassKg)
{
}

bool PropellantTank::isValid() const noexcept
{
    return std::isfinite(capacityKg_)
        && std::isfinite(propellantMassKg_)
        && capacityKg_ > 0.0
        && propellantMassKg_ >= 0.0
        && propellantMassKg_ <= capacityKg_;
}

bool PropellantTank::consume(double massKg) noexcept
{
    if (!isValid() || !std::isfinite(massKg) || massKg <= 0.0
        || massKg > propellantMassKg_) {
        return false;
    }

    propellantMassKg_ -= massKg;
    return true;
}

bool PropellantTank::refill(double massKg) noexcept
{
    if (!isValid() || !std::isfinite(massKg) || massKg <= 0.0
        || massKg > remainingCapacityKg()) {
        return false;
    }

    propellantMassKg_ += massKg;
    return true;
}

double PropellantTank::capacityKg() const noexcept
{
    return capacityKg_;
}

double PropellantTank::propellantMassKg() const noexcept
{
    return propellantMassKg_;
}

double PropellantTank::remainingCapacityKg() const noexcept
{
    return capacityKg_ - propellantMassKg_;
}

} // namespace orbit::core
