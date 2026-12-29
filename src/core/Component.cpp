#include "Component.h"

#include <cmath>

namespace orbit::core {

bool ComponentState::isValid() const noexcept
{
    switch (family) {
    case ComponentFamily::Cpu:
    case ComponentFamily::Battery:
    case ComponentFamily::SolarPanel:
    case ComponentFamily::Insulation:
    case ComponentFamily::Thruster:
    case ComponentFamily::FuelTank:
    case ComponentFamily::CollectionScoop:
    case ComponentFamily::Frame:
    case ComponentFamily::Cables:
    case ComponentFamily::Pdu:
        break;
    default:
        return false;
    }

    return !definitionId.empty()
        && !rarityId.empty()
        && std::isfinite(quality)
        && quality >= 0.0
        && std::isfinite(condition)
        && condition >= 0.0
        && condition <= 1.0
        && std::isfinite(massKg)
        && massKg > 0.0;
}

} // namespace orbit::core
