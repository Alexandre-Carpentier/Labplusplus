#pragma once
#include "AcquisitionSession.h"

class cDaqmx;
class cPlot;
class cVoltage;
class cVoltageRs;

namespace DeviceComponents
{
    /// Describe the DAQmx model and both driver backends.
    DeviceDescriptor NiDaqmx();
    /// Commit the current channel and collect the full DAQ configuration and log header.
    CURRENT_DEVICE_CONFIG_STRUCT CaptureDaq(cDaqmx& view, cPlot& plot, std::string& header);
    /// Describe the USB and serial supply models.
    DeviceDescriptor Keithley2280();
    DeviceDescriptor Rs6005();
    /// Capture the selected supply address and enabled state.
    CURRENT_DEVICE_CONFIG_STRUCT CaptureSupply(cVoltage& view);
    CURRENT_DEVICE_CONFIG_STRUCT CaptureSupply(cVoltageRs& view);
}
