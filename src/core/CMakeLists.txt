add_library(orbit_core STATIC
    SimulationClock.cpp
    OrbitalSimulation.cpp
    OrbitalDebris.cpp
    OrbitalRuntime.cpp
    LateralSteering.cpp
    OrbitalElements.cpp
    TransferPacing.cpp
    Component.cpp
    ComponentInventory.cpp
    ComponentCatalog.cpp
    BaseCampaign.cpp
    SatelliteAssembly.cpp
    SatelliteMass.cpp
    PropellantTank.cpp
    PropulsionController.cpp
    TransferBurnSequence.cpp
    PacedTransferExecution.cpp
    PrototypeNavigation.cpp
    OrbitalTrajectory.cpp
    ManualFlightController.cpp
    CargoHold.cpp
    SalvageField.cpp
    PrototypeSalvage.cpp
    ThrustPhysics.cpp
    FlightCommandController.cpp
)
target_include_directories(orbit_core PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_compile_features(orbit_core PUBLIC cxx_std_20)
set_target_properties(orbit_core PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
