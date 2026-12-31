#include "AcquisitionSession.h"
#include <algorithm>
#include <stdexcept>

void DeviceRegistry::Register(DeviceDescriptor descriptor, Capture capture, LegacyDriver legacy)
{
    entries.push_back({std::move(descriptor), std::move(capture), std::move(legacy)});
}

DriverList DeviceRegistry::Prepare() const
{
    DriverList drivers;
    for (const auto& entry : entries)
    {
        auto settings = entry.capture();
        if (!settings.device_enabled)
            continue;

        const auto& model = entry.descriptor;
        std::shared_ptr<cMeasurement> driver;
        if (entry.legacy)
        {
            driver = entry.legacy();
        }
        else
        {
            if (settings.device_addr.empty())
                throw std::runtime_error(model.model + " has no selected address.");
            const auto& create = settings.device_addr == "Simulated" ? model.simulated : model.real;
            driver = create();
        }
        if (!driver)
            throw std::runtime_error(model.model + " has no available driver.");

        driver->set_configuration_struct(&settings);
        drivers.push_back(std::move(driver));
    }
    return drivers;
}

void AcquisitionSession::Start(DriverList drivers)
{
    if (!owners.empty())
        throw std::logic_error("Acquisition is already running.");
    if (drivers.empty())
        throw std::runtime_error("Enable an instrument before starting acquisition.");

    active.reserve(drivers.size());
    owners = std::move(drivers);
    try
    {
        for (const auto& driver : owners)
        {
            if (!driver || std::find(active.begin(), active.end(), driver.get()) != active.end())
                throw std::logic_error("Invalid or duplicate driver in acquisition.");
            active.push_back(driver.get());
            if (driver->launch_device() < 0)
                throw std::runtime_error("Failed to launch " + driver->device_name() + ".");
            driver->start_device();
        }
    }
    catch (...)
    {
        Stop();
        throw;
    }
}

void AcquisitionSession::Stop() noexcept
{
    while (!active.empty())
    {
        auto* driver = active.back();
        active.pop_back();
        try { driver->stop_device(); }
        catch (...) { std::fputs("[!]Failed to stop an instrument.\n", stderr); }
    }
    owners.clear();
}

size_t AcquisitionSession::ChannelCount() const
{
    size_t count = 0;
    for (auto* driver : active)
        count += driver->chan_count();
    return count;
}
