#include "DeviceComponents.h"
#include "cSupplysim.h"
#include "cSupplyusb.h"
#include "cSupplyrssim.h"
#include "cSupplyrsusb.h"
#include "cVoltage.h"
#include "cVoltageRs.h"

DeviceDescriptor DeviceComponents::Keithley2280()
{
    return {"2280S", L"2280S", "Volt", 1, 1,
        [] { return std::make_unique<cSupplyusb>(); },
        [] { return std::make_unique<cSupplysim>(); }};
}

DeviceDescriptor DeviceComponents::Rs6005()
{
    return {"RS6005P", L"RS6005P", "Volt", 1, 1,
        [] { return std::make_unique<cSupplyrsusb>(); },
        [] { return std::make_unique<cSupplyrssim>(); }};
}

CURRENT_DEVICE_CONFIG_STRUCT DeviceComponents::CaptureSupply(cVoltage& view)
{
    view.save_current_device_config(0);
    return *view.GetVoltageConfigStruct();
}

CURRENT_DEVICE_CONFIG_STRUCT DeviceComponents::CaptureSupply(cVoltageRs& view)
{
    view.save_current_device_config(0);
    return *view.GetVoltageConfigStruct();
}
