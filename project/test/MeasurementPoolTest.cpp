#include "cMeasurementmanager.h"
#include "cSupplysim.h"
#include "cSupplyrssim.h"
#include "cOscopesim.h"
#include "c6510sim.h"

int main()
{
    cMeasurementmanager manager;
    cMeasurement* supply = new cSupplysim;
    manager.set_measurement(supply);

    // Selecting a second panel first clears its empty selection.
    cMeasurement* rs = nullptr;
    manager.DestroySubsystem(rs);
    rs = new cSupplyrssim;
    manager.set_measurement(rs);
    cMeasurement* scope = new cOscopesim;
    cMeasurement* meter = new c6510sim;
    manager.set_measurement(scope);
    manager.set_measurement(meter);

    using Pool = std::vector<cMeasurement*>;
    if (manager.get_measurement_pool() != Pool{supply, rs, scope, meter})
        return 1;

    const auto previousId = rs->InstanceId();
    manager.DestroySubsystem(rs);
    if (rs || manager.get_measurement_pool() != Pool{supply, scope, meter})
        return 2;

    rs = new cSupplyrssim;
    manager.set_measurement(rs);
    if (rs->InstanceId() == previousId || manager.get_measurement_pool() != Pool{supply, scope, meter, rs})
        return 3;

    for (auto* device : manager.get_measurement_pool())
    {
        if (device->launch_device() < 0)
            return 4;
        device->read();
    }
    manager.stop_all_devices();
    manager.DestroySubsystem(scope);
    manager.DestroySubsystem(meter);
    manager.DestroySubsystem(rs);
    manager.DestroySubsystem(supply);
    return manager.get_measurement_pool_size() == 0 ? 0 : 5;
}
