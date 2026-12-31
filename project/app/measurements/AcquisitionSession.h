#pragma once
#include "cMeasurement.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

// Signal groups follow the order of the built-in configuration pages.
namespace SignalGroup
{
    inline constexpr size_t Keithley2280 = VALVE_CONTROLER_INSTR + 1;
    inline constexpr size_t Rs6005 = Keithley2280 + 1;
    inline constexpr size_t Scope = Rs6005 + 1;
    inline constexpr size_t Meter6510 = Scope + 1;
}

struct DeviceDescriptor
{
    std::string model;
    std::wstring page;
    std::string unit;
    size_t inputs;
    size_t outputs;
    using Factory = std::function<std::unique_ptr<cMeasurement>()>;
    Factory real;
    Factory simulated;
    // DAQ outputs are addressed by their physical channel index, including gaps.
    size_t tableSlots = 0;
};

using DriverList = std::vector<std::shared_ptr<cMeasurement>>;

class DeviceRegistry
{
public:
    using Capture = std::function<CURRENT_DEVICE_CONFIG_STRUCT()>;
    using LegacyDriver = std::function<std::shared_ptr<cMeasurement>()>;

    /// Bind one configuration page to its factories or a legacy driver lease.
    void Register(DeviceDescriptor descriptor, Capture capture, LegacyDriver legacy = {});
    /// Capture settings on the UI thread and configure all enabled devices before launch.
    DriverList Prepare() const;

private:
    struct Entry
    {
        DeviceDescriptor descriptor;
        Capture capture;
        LegacyDriver legacy;
    };
    std::vector<Entry> entries;
};

class AcquisitionSession final
{
public:
    AcquisitionSession() = default;
    AcquisitionSession(const AcquisitionSession&) = delete;
    AcquisitionSession& operator=(const AcquisitionSession&) = delete;
    ~AcquisitionSession() { Stop(); }

    /// Launch one ordered snapshot. Roll back on failure, including the failing driver.
    void Start(DriverList drivers);
    /// Stop in reverse launch order after the polling worker has joined.
    void Stop() noexcept;
    /// Borrow the active drivers until Stop.
    const std::vector<cMeasurement*>& Devices() const noexcept { return active; }
    /// Return the total channel count of this run.
    size_t ChannelCount() const;

private:
    DriverList owners;
    std::vector<cMeasurement*> active;
};
