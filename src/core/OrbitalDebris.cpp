#include "OrbitalDebris.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace orbit::core {

OrbitalDebrisField::OrbitalDebrisField(OrbitalSimulation simulation) noexcept
    : simulation_(simulation)
{
}

bool OrbitalDebrisField::add(OrbitalDebris debris)
{
    if (!simulation_.isValid() || !isUsable(debris)) {
        return false;
    }

    const auto duplicate = std::find_if(
        items_.begin(), items_.end(),
        [&debris](const OrbitalDebris &item) { return item.id == debris.id; });
    if (duplicate != items_.end()) {
        return false;
    }

    items_.push_back(debris);
    return true;
}

bool OrbitalDebrisField::remove(std::uint64_t id) noexcept
{
    const auto found = std::find_if(
        items_.begin(), items_.end(),
        [id](const OrbitalDebris &item) { return item.id == id; });
    if (found == items_.end()) {
        return false;
    }

    items_.erase(found);
    return true;
}

bool OrbitalDebrisField::advance(double deltaSeconds)
{
    if (!simulation_.isValid() || !std::isfinite(deltaSeconds)
        || deltaSeconds <= 0.0) {
        return false;
    }

    auto nextItems = items_;
    for (auto &debris : nextItems) {
        if (!simulation_.advance(debris.state, {}, deltaSeconds)) {
            return false;
        }
    }

    items_.swap(nextItems);
    return true;
}

bool OrbitalDebrisField::findWithinDistance(
    Vector2 positionKm,
    double radiusKm,
    std::vector<std::uint64_t> &matchingIds
) const
{
    if (!positionKm.isFinite() || !std::isfinite(radiusKm) || radiusKm < 0.0) {
        return false;
    }

    std::vector<std::uint64_t> matches;
    matches.reserve(items_.size());
    for (const auto &debris : items_) {
        const double distanceKm = std::hypot(
            debris.state.positionKm.x - positionKm.x,
            debris.state.positionKm.y - positionKm.y);
        if (!std::isfinite(distanceKm)) {
            return false;
        }
        if (distanceKm <= radiusKm) {
            matches.push_back(debris.id);
        }
    }

    matchingIds.swap(matches);
    return true;
}

const std::vector<OrbitalDebris> &OrbitalDebrisField::items() const noexcept
{
    return items_;
}

std::size_t OrbitalDebrisField::size() const noexcept
{
    return items_.size();
}

bool OrbitalDebrisField::empty() const noexcept
{
    return items_.empty();
}

bool OrbitalDebrisField::isUsable(const OrbitalDebris &debris) noexcept
{
    if (!debris.state.isFinite()) {
        return false;
    }

    const double radiusKm = std::hypot(
        debris.state.positionKm.x, debris.state.positionKm.y);
    return std::isfinite(radiusKm) && radiusKm > 0.0;
}

} // namespace orbit::core
