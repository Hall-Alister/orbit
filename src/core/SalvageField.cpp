#include "SalvageField.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace orbit::core {

namespace {
constexpr double ReleaseRadiusScale = 1.10;
constexpr double CapacityToleranceKg = 1e-12;
} // namespace

bool SalvageYield::isValid() const noexcept
{
    const double massKg = totalMassKg();
    if (!std::isfinite(massKg) || massKg <= 0.0) {
        return false;
    }
    if (materials.empty() && !component.has_value()) {
        return false;
    }
    for (const MaterialYield &material : materials) {
        if (!isValidCargoMaterial(material.material)
            || !std::isfinite(material.massKg)
            || material.massKg <= 0.0) {
            return false;
        }
    }
    if (component.has_value() && !component->isValid()) {
        return false;
    }
    return true;
}

double SalvageYield::totalMassKg() const noexcept
{
    double total = 0.0;
    for (const MaterialYield &material : materials) {
        if (!std::isfinite(material.massKg) || material.massKg <= 0.0) {
            return 0.0;
        }
        total += material.massKg;
    }
    if (component.has_value()) {
        if (!std::isfinite(component->massKg) || component->massKg <= 0.0) {
            return 0.0;
        }
        total += component->massKg;
    }
    return std::isfinite(total) ? total : 0.0;
}

bool SalvageObjectDefinition::isValid() const noexcept
{
    if (name.empty() || !state.isFinite()) {
        return false;
    }
    const double radiusKm = std::hypot(
        state.positionKm.x, state.positionKm.y);
    if (!std::isfinite(radiusKm) || radiusKm <= 0.0) {
        return false;
    }
    if (sizeClass == DebrisSizeClass::Small) {
        if (passYields.size() != 1) {
            return false;
        }
    } else if (sizeClass == DebrisSizeClass::Large) {
        if (passYields.size() < 2) {
            return false;
        }
    } else {
        return false;
    }
    for (const SalvageYield &yield : passYields) {
        if (!yield.isValid()) {
            return false;
        }
    }
    return true;
}

bool SalvageField::add(
    std::uint64_t id,
    SalvageObjectDefinition definition
)
{
    if (id == 0 || !definition.isValid()) {
        return false;
    }
    if (!debris_.add(OrbitalDebris{id, definition.state})) {
        return false;
    }
    entries_.push_back(Entry{id, std::move(definition)});
    return true;
}

bool SalvageField::advanceFixedSteps(
    std::uint32_t steps,
    double fixedStepSeconds
) noexcept
{
    if (!std::isfinite(fixedStepSeconds) || fixedStepSeconds <= 0.0) {
        return false;
    }
    if (steps == 0) {
        return true;
    }

    OrbitalDebrisField candidate = debris_;
    for (std::uint32_t step = 0; step < steps; ++step) {
        if (!candidate.advance(fixedStepSeconds)) {
            return false;
        }
    }
    debris_ = std::move(candidate);
    return true;
}

bool SalvageField::processCapturePasses(
    const OrbitalState &satelliteState,
    double captureRadiusKm,
    CargoHold &cargo,
    std::vector<SalvageEvent> &events
) noexcept
{
    if (!satelliteState.isFinite() || !std::isfinite(captureRadiusKm)
        || captureRadiusKm <= 0.0 || !cargo.isValid()) {
        return false;
    }
    const double releaseRadiusKm = captureRadiusKm * ReleaseRadiusScale;
    if (!std::isfinite(releaseRadiusKm)) {
        return false;
    }

    std::vector<std::uint64_t> completedIds;
    for (Entry &entry : entries_) {
        const OrbitalDebris *debris = findDebris(entry.id);
        if (!debris) {
            continue;
        }
        const double distanceKm = std::hypot(
            debris->state.positionKm.x - satelliteState.positionKm.x,
            debris->state.positionKm.y - satelliteState.positionKm.y);
        if (!std::isfinite(distanceKm)) {
            return false;
        }

        if (!entry.inCaptureEnvelope) {
            if (distanceKm > captureRadiusKm) {
                continue;
            }
            entry.inCaptureEnvelope = true;

            const int requiredPasses =
                static_cast<int>(entry.definition.passYields.size());
            if (entry.passesCompleted < 0
                || entry.passesCompleted >= requiredPasses) {
                continue;
            }
            const SalvageYield &yield =
                entry.definition.passYields[
                    static_cast<std::size_t>(entry.passesCompleted)];
            const double chunkMassKg = yield.totalMassKg();

            CargoHold candidate = cargo;
            bool accepted = candidate.canFit(chunkMassKg);
            if (accepted) {
                for (const MaterialYield &material : yield.materials) {
                    if (!candidate.addMaterial(
                            material.material, material.massKg)) {
                        accepted = false;
                        break;
                    }
                }
            }
            if (accepted && yield.component.has_value()) {
                accepted = candidate.addComponent(*yield.component);
            }

            if (!accepted) {
                SalvageEvent event;
                event.type = SalvageEvent::Type::CargoFull;
                event.debrisId = entry.id;
                event.name = entry.definition.name;
                event.chunkMassKg = chunkMassKg;
                event.passesCompleted = entry.passesCompleted;
                event.passesRequired = requiredPasses;
                event.includesComponent = yield.component.has_value();
                events.push_back(std::move(event));
                continue;
            }

            cargo = std::move(candidate);
            ++entry.passesCompleted;

            SalvageEvent event;
            event.debrisId = entry.id;
            event.name = entry.definition.name;
            event.chunkMassKg = chunkMassKg;
            event.passesCompleted = entry.passesCompleted;
            event.passesRequired = requiredPasses;
            event.includesComponent = yield.component.has_value();

            const bool isSmall =
                entry.definition.sizeClass == DebrisSizeClass::Small;
            const bool completed =
                entry.passesCompleted >= requiredPasses;

            if (isSmall) {
                event.type = SalvageEvent::Type::SmallRecovered;
                completedIds.push_back(entry.id);
            } else if (completed) {
                event.type = SalvageEvent::Type::LargeCompleted;
                completedIds.push_back(entry.id);
            } else {
                event.type = SalvageEvent::Type::LargeChunkRecovered;
            }
            events.push_back(std::move(event));
        } else if (distanceKm > releaseRadiusKm) {
            entry.inCaptureEnvelope = false;
        }
    }

    for (const std::uint64_t id : completedIds) {
        (void)debris_.remove(id);
    }
    if (!completedIds.empty()) {
        entries_.erase(
            std::remove_if(
                entries_.begin(), entries_.end(),
                [&completedIds](const Entry &entry) {
                    return std::find(
                               completedIds.begin(), completedIds.end(),
                               entry.id)
                        != completedIds.end();
                }),
            entries_.end());
    }
    return true;
}

std::vector<SalvageContactSnapshot> SalvageField::contacts(
    const Vector2 &satellitePositionKm
) const
{
    std::vector<SalvageContactSnapshot> result;
    if (!satellitePositionKm.isFinite()) {
        return result;
    }
    result.reserve(entries_.size());
    for (const Entry &entry : entries_) {
        const OrbitalDebris *debris = findDebris(entry.id);
        if (!debris) {
            continue;
        }
        const double distanceKm = std::hypot(
            debris->state.positionKm.x - satellitePositionKm.x,
            debris->state.positionKm.y - satellitePositionKm.y);
        if (!std::isfinite(distanceKm)) {
            continue;
        }
        SalvageContactSnapshot snapshot;
        snapshot.id = entry.id;
        snapshot.name = entry.definition.name;
        snapshot.sizeClass = entry.definition.sizeClass;
        snapshot.positionKm = debris->state.positionKm;
        snapshot.velocityKmPerSecond = debris->state.velocityKmPerSecond;
        snapshot.distanceKm = distanceKm;
        snapshot.passesCompleted = entry.passesCompleted;
        snapshot.passesRequired =
            static_cast<int>(entry.definition.passYields.size());
        snapshot.inCaptureEnvelope = entry.inCaptureEnvelope;
        result.push_back(std::move(snapshot));
    }
    return result;
}

std::size_t SalvageField::size() const noexcept
{
    return entries_.size();
}

bool SalvageField::empty() const noexcept
{
    return entries_.empty();
}

SalvageField::Entry *SalvageField::findEntry(std::uint64_t id) noexcept
{
    const auto found = std::find_if(
        entries_.begin(), entries_.end(),
        [id](const Entry &entry) { return entry.id == id; });
    return found == entries_.end() ? nullptr : &(*found);
}

const OrbitalDebris *SalvageField::findDebris(std::uint64_t id) const noexcept
{
    const auto &items = debris_.items();
    const auto found = std::find_if(
        items.begin(), items.end(),
        [id](const OrbitalDebris &debris) { return debris.id == id; });
    return found == items.end() ? nullptr : &(*found);
}

} // namespace orbit::core
