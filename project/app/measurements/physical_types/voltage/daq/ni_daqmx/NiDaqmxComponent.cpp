#include "DeviceComponents.h"
#include "cDaqmx.h"
#include "cNiDaq.h"
#include "cNiDaqsim.h"
#include "cPlot.h"
#include <format>
#include <stdexcept>

DeviceDescriptor DeviceComponents::NiDaqmx()
{
    return {"NI-DAQ", L"NI-DAQ", "Volt", 32, 16,
        [] { return std::make_unique<cNiDaq>(); },
        [] { return std::make_unique<cNiDaqsim>(); }, max_chan_number};
}

CURRENT_DEVICE_CONFIG_STRUCT DeviceComponents::CaptureDaq(cDaqmx& view, cPlot& plot, std::string& header)
{
    const auto selected = view.get_channel_index();
    view.save_current_device_config(selected);
    auto& config = *view.GetDaqConfigStruct();
    if (!config.device_enabled)
        return config;

    const auto address = config.device_name.ToStdString();
    if (address.empty() || (address != "Simulated" && !view.isDeviceMeasurable(address)))
        throw std::runtime_error("Select a measurable NI-DAQ device.");

    view.save_current_chan_config(selected);

    // Keep the editor's complete persisted settings, including unused channels.
    auto snapshot = config;
    snapshot.device_addr = config.device_name;
    if (snapshot.channel_enabled.size() > max_chan_number)
        throw std::runtime_error("NI-DAQ configuration exceeds the channel limit.");
    snapshot.chan_number = static_cast<int>(snapshot.channel_enabled.size());
    int signal = plot.GetButtonBaseID();
    for (size_t channel = 0; channel < snapshot.channel_enabled.size(); ++channel)
    {
        if (!snapshot.channel_enabled[channel])
            continue;
        if (channel >= max_chan_number || channel >= snapshot.channel_mode.size()
            || channel >= snapshot.channel_permision.size())
            throw std::runtime_error("An enabled NI-DAQ channel is unavailable on the selected device.");

        plot.set_signal_name(snapshot.channel_name.at(channel), signal);
        const auto& filter = snapshot.channel_filter[channel];
        plot.set_signal_filter(filter == "EMA" ? FILTER_EMA :
            filter == "Hanning" ? FILTER_HANNING : FILTER_NONE, signal);
        double intensity = 0.5;
        snapshot.channel_filter_intensity[channel].ToCDouble(&intensity);
        plot.set_signal_filter_threshold(static_cast<float>(intensity), signal++);
        header += std::format("{}::{}\t", snapshot.device_serial_number[channel].ToStdString(),
            snapshot.channel_serial_number[channel].ToStdString());
    }
    // A DAQ page can be open before any channels have been selected.
    snapshot.device_enabled = signal != plot.GetButtonBaseID();
    view.serialize(address);
    return snapshot;
}
