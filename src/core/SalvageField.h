#pragma once

#include "CargoHold.h"
#include "OrbitalDebris.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace orbit::core {

enum class DebrisSizeClass {
    Small,
    Large
};

struct MaterialYield final {
    CargoMaterial material = CargoMaterial::ScrapMetal;
    double massKg = 0.0;
};

struct SalvageYield final {
    std::vector<MaterialYield> materials;
    std::optional<ComponentState> component;

    [[nodiscard]] bool isValid() const noexcept;
    [[nodiscard]] double totalMassKg() const noexcept;
};

// A salvage object definition pairs an orbital state with deterministic pass
// yields. The caller supplies the yields; this layer does not invent values,
// capture probability, or collection equipment performance.
struct SalvageObjectDefinition final {
    std::string name;
    DebrisSizeClass sizeClass = DebrisSizeClass::Small;
    OrbitalState state{};
    std::vector<SalvageYield> passYields;

    [[nodiscard]] bool isValid() const noexcept;
};

struct SalvageEvent final {
    enum class Type {
        SmallRecovered,
        LargeChunkRecovered,
        LargeCompleted,
        CargoFull
    };

    Type type = Type::SmallRecovered;
    std::uint64_t debrisId = 0;
    std::string name;
    double chunkMassKg = 0.0;
    int passesCompleted = 0;
    int passesRequired = 0;
    bool includesComponent = false;
};

struct SalvageContactSnapshot final {
    std::uint64_t id = 0;
    std::string name;
    DebrisSizeClass sizeClass = DebrisSizeClass::Small;
    Vector2 positionKm{};
    Vector2 velocityKmPerSecond{};
    double distanceKm = 0.0;
    int passesCompleted = 0;
    int passesRequired = 0;
    bool inCaptureEnvelope = false;
};

// Deterministic passive salvage field. Objects move under the existing
// two-body debris model. Ordinary capture triggers once when an object enters
// a caller-supplied circular capture radius and resets only after the object
// leaves a slightly larger release radius. Recovery requires the whole next
// deterministic chunk to fit in the caller's CargoHold; otherwise cargo and
// object progress stay unchanged and a CargoFull event is reported.
class SalvageField final {
public:
    SalvageField() noexcept = default;

    [[nodiscard]] bool add(
        std::uint64_t id,
        SalvageObjectDefinition definition
    );

    [[nodiscard]] bool advanceFixedSteps(
        std::uint32_t steps,
        double fixedStepSeconds
    ) noexcept;

    // Appends pass events to `events`. Invalid arguments return false without
    // changing cargo, progress, or latch state.
    [[nodiscard]] bool processCapturePasses(
        const OrbitalState &satelliteState,
        double captureRadiusKm,
        CargoHold &cargo,
        std::vector<SalvageEvent> &events
    ) noexcept;

    [[nodiscard]] std::vector<SalvageContactSnapshot> contacts(
        const Vector2 &satellitePositionKm
    ) const;

    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool empty() const noexcept;

private:
    struct Entry final {
        std::uint64_t id = 0;
        SalvageObjectDefinition definition;
        int passesCompleted = 0;
        bool inCaptureEnvelope = false;
    };

    [[nodiscard]] Entry *findEntry(std::uint64_t id) noexcept;
    [[nodiscard]] const OrbitalDebris *findDebris(std::uint64_t id) const noexcept;

    OrbitalDebrisField debris_;
    std::vector<Entry> entries_;
};

} // namespace orbit::core
